#include "xport.h"
#if USE_NET
    #include "game.h"
    #include "net.h"
    #include "psx_gpu.h"
    #include <string.h>
    #include <stdarg.h>
    #if defined(AP_WIN)
    #define WIN32_LEAN_AND_MEAN
    #include <windows.h>
    #else
    #include <emscripten.h>
    #endif

enum
{
    ROUTES = 24,
    CARS = 8,
    MODES = 5,
    STAGES = ROUTES * CARS * MODES
};

static const NET_SESSION_CONFIG config = {"dr", "DRRM", "DRPK", "DRLN", 7, STAGES, CARS, 0x44520102, 37869, xport_frame, 0, 1, NET_SESSION_SPARSE};

enum
{
    DISCONNECTED = 0x4000ffff,
    LIMIT = NET_SESSION_CAPACITY
};

static NET_SESSION *session, *sources[2];
static uint32 cursor, slot, match, tick, selected, completed, host_token, drivers, field_size, driver_token[LIMIT], driver_generation[LIMIT];
static uint64 deadline;
static sint32 quick, ready, joined, failed, leaving, editing, creating, admitting, fill, returning, hosting;
static char room_name[25], password[25], room_id[37];
static uint32 source, edit_screen;
static GAME_SELECTION previous;
static uint8 pads[2][8];
static FILE *trace;
static void text_input(const XPORT_TEXT_FRAME *frame);
static sint32 pad_opening;
static char original_text[NET_SESSION_TEXT_LIMIT + 1];
static sint32 typing, release_buttons, paused;
static sint32 start_pending;
static uint32 keyboard_focus, lobby_host;
static const char keys[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ *ab0123456789";

#if defined(AP_WIN)
// keep simultaneous local drivers in separate profiles
static HANDLE profile = INVALID_HANDLE_VALUE;
#endif

static struct
{
    char id[37], endpoint[256];
    uint32 token, source;
} identity;

static const char *directory_url(void)
{
    const char *endpoint = getenv("DR_NET_DIRECTORY");
    return endpoint && *endpoint ? endpoint : "https://xport-net.xproger.workers.dev";
}

#if defined(AP_WEB)
EM_JS(sint32, web_option, (const char *key), {
    return new URLSearchParams(location.search).get(UTF8ToString(key)) === "1";
});

EM_JS(uint32, web_member_read, (char *id, const char *endpoint), {
    try {
        const item = JSON.parse(sessionStorage.getItem("dr.room"));
        if (!item || typeof item.id !== "string" || item.id.length !== 36 || item.url !== UTF8ToString(endpoint)) return 0;
        stringToUTF8(item.id, id, 37);
        return item.token >>> 0;
    } catch (e) { return 0; }
});

EM_JS(void, web_member_write, (const char *id, const char *endpoint, uint32 token), {
    try {
        sessionStorage.setItem("dr.room",JSON.stringify({id:UTF8ToString(id),url:UTF8ToString(endpoint),token:token>>>0}));
    } catch (e) {}
});
#endif

static void load_profile(void)
{
#if defined(AP_WEB)
    identity.token = web_member_read(identity.id, directory_url());
    snprintf(identity.endpoint, sizeof(identity.endpoint), "%s", directory_url());
#else
    if (profile != INVALID_HANDLE_VALUE)
        return;
    const char *root = getenv("LOCALAPPDATA");
    if (!root || !*root)
        return;
    for (uint32 i = 0; i < LIMIT; ++i)
    {
        char path[MAX_PATH];
        int n = snprintf(path, sizeof(path), "%s\\DemolitionRacer-%u.net", root, i);
        if (n < 0 || n >= MAX_PATH)
            return;
        profile = CreateFileA(path, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
        if (profile == INVALID_HANDLE_VALUE)
            continue;
        DWORD bytes;
        if (!ReadFile(profile, &identity, sizeof(identity), &bytes, NULL) || bytes != sizeof(identity) || identity.id[36] || identity.endpoint[255])
            memset(&identity, 0, sizeof(identity));
        break;
    }
#endif
}

static void remember_member(const NET_SESSION_VIEW *v)
{
    snprintf(identity.id, sizeof(identity.id), "%s", v->room.directory.id);
    snprintf(identity.endpoint, sizeof(identity.endpoint), "%s", source ? "lan" : directory_url());
    identity.token = v->token;
    identity.source = source;
#if defined(AP_WEB)
    web_member_write(identity.id, identity.endpoint, identity.token);
#else
    if (profile != INVALID_HANDLE_VALUE)
    {
        DWORD bytes;
        SetFilePointer(profile, 0, NULL, FILE_BEGIN);
        WriteFile(profile, &identity, sizeof(identity), &bytes, NULL);
    }
#endif
}

static uint32 last_buttons;
static uint64 chat_until;
static char pending_chat[NET_SESSION_TEXT_LIMIT + 1];
static char chat[NET_SESSION_TEXT_LIMIT + 1];

static void stop_typing(void)
{
    if (typing)
    {
        xport_text_receiver(NULL);
        xport_text_capture(0);
    }
    typing = 0;
}

static GAME_SETTINGS saved_settings;
static GAME_SELECTION saved_selection;
static RACE_OPTIONS saved_options;
static PAD_SETTINGS saved_pad[2];
static CHEATS saved_cheats;
static const char *notice;
static uint64 notice_until;

static void message(const char *text)
{
    notice = text;
    notice_until = xport_frame() + FIELD_RATE * 3;
}

static void close_session(void)
{
    stop_typing();
    for (uint32 i = 0; i < 2; ++i)
    {
        if (sources[i])
            net_session_close(sources[i]);
        sources[i] = NULL;
    }
    session = NULL;
    joined = ready = leaving = editing = creating = admitting = returning = 0;
    completed = lobby_host = start_pending = 0;
    pending_chat[0] = 0;
    cursor = 0;
}

#if defined(AP_WIN)
static void cleanup(void)
{
    xport_set_quit_handoff(NULL);
    if (session && net_session_view(session)->admitted && net_session_leave(session) == NET_OK)
    {
        uint64 until = xport_frame() + 2 * FIELD_RATE;
        do
        {
            net_session_poll(session);
            if (!net_session_view(session)->admitted)
                break;
            xport_timer_wait_frame(xport_frame() + 1);
        } while (xport_frame() < until);
    }
    close_session();
    if (profile != INVALID_HANDLE_VALUE)
        CloseHandle(profile);
    profile = INVALID_HANDLE_VALUE;
    if (trace)
        fclose(trace);
    trace = NULL;
}

#endif
void online_init(void)
{
#if defined(AP_WEB)
    quick = web_option("online");
    if (web_option("nettrace"))
        trace = stdout;
#else
    quick = __argc > 1 && (!strcmp(__argv[1], "--online") || !strcmp(__argv[1], "--lan"));
    xport_set_quit_handoff(cleanup);
    const char *path = getenv("DR_NET_TRACE");
    if (path && *path)
        trace = fopen(path, "w");
#endif
}

sint32 online_active(void)
{
    return match != 0;
}

sint32 online_quick(void)
{
    return quick;
}

uint32 online_slot(void)
{
    return match ? slot : 0;
}

uint8 *online_packet(uint32 player)
{
    return pads[player];
}

static uint32 route(uint32 stage)
{
    uint32 i = stage % ROUTES;
    // ten circuits, three bowls, reverse circuits and the extra meltdown layout
    if (i < 10)
        return track_routes[80 + i];
    if (i < 13)
        return track_routes[96 + i - 10];
    return i < 23 ? track_routes[80 + i - 13] + 15 : 4;
}

static uint32 car(uint32 stage)
{
    return stage / ROUTES % CARS;
}

static uint32 mode(uint32 stage)
{
    return stage / (ROUTES * CARS);
}

static const char *track(uint32 stage)
{
    return route(stage) == 4 ? "MELTDOWN 1" : route(stage) % 15 == 7 ? "MELTDOWN 2" : menu_track_names[route(stage) % 15];
}

static uint32 row_count, next_page;
static char labels[16][96];

static void menu_letters(char *text)
{
    for (char *p = text; *p; ++p)
    {
        if (*p >= 'a' && *p <= 'z')
            *p -= 32;
        else if (*p < 32 || *p > 'Z')
            *p = ' ';
    }
}

static void line(uint32 y, uint32 font, uint32 style, const char *format, ...)
{
    uint32 row = y == 27 ? 0 : ++row_count;
    XASSERT(row < 16);
    MENU_OBJECT *entry = menu_objects.node + row;
    MENU_LABEL *label = menu_labels + LABEL_NET_TITLE + row;
    char *text = labels[row];
    va_list args;
    va_start(args, format);
    vsnprintf(text, sizeof(labels[row]), format, args);
    va_end(args);
    menu_letters(text);
    uint32 max = y == 213 ? 370 : row ? 442 : 390;
    if (font == 2 && menu_text_half_width(font, text) * 2 > max)
        font = 0;
    size_t n = strlen(text);
    while (n && (text[n - 1] == ' ' || menu_text_half_width(font, text) * 2 > max))
    {
        text[--n] = 0;
    }
    label->text[game_selection.language] = text;
    label->font = font;
    label->style = font == 2 || style == 1 ? 2 : style;
    entry->size[0] = menu_text_half_width(font, text) * 2;
    entry->size[1] = menu_fonts.row[font].cell_h + menu_fonts.row[font].baseline;
    entry->blink = 0;
    if (row)
    {
        entry->desc->start[1] = entry->desc->pos[1] = y;
        entry->desc->pos[0] = y == 213 ? 28 : 0x00020100;
    }
    if (style == 1)
    {
        menu_objects.cursor_visible = 1;
        if (menu_nav.sel != row - 1)
        {
            menu_nav.prev = menu_nav.sel;
            menu_nav.sel = row - 1;
            for (uint32 i = 0; i < 5; ++i)
            {
                MENU_OBJECT *part = menu_objects.node + menu_nav.cursor_first + i;
                part->phase[1] = 0;
                part->desc->start[1] = part->desc->pos[1];
            }
        }
    }
}

static void screen(uint32 id)
{
    menu_flow.scr = id;
    menu_flow.next_scr = ~0u;
    menu_flow.action = menu_flow.anim_phase = menu_flow.transition_ticks = 0;
    menu_open(id);
}

void online_transition(uint32 target)
{
    next_page = target + 1;
    if (menu_flow.anim_phase != 1)
        menu_begin_exit();
    menu_flow.anim_phase = 1;
}

static void poll_sources(void)
{
    for (uint32 i = 0; i < 2; ++i)
    {
        if (sources[i])
            net_session_poll(sources[i]);
    }
}

sint32 online_transition_step(void)
{
    if (!next_page)
        return 0;
    poll_sources();
    if (!menu_flow.transition_ticks)
    {
        uint32 id = next_page - 1;
        next_page = 0;
        screen(id);
    }
    return 1;
}

static void open_list(void)
{
    close_session();
    load_profile();
    sources[0] = net_session_open(&config, directory_url());
#if defined(AP_WIN)
    sources[1] = net_session_open(&config, "lan");
#endif
    for (uint32 i = 0; i < 2; ++i)
    {
        if (sources[i])
            net_session_waiting_room(sources[i]);
    }
    if (!sources[0] && !sources[1])
        message("NETWORK UNAVAILABLE");
}

void online_browser(void)
{
    online_transition(22);
    open_list();
}

void online_enter(void)
{
    if (quick)
    {
        quick = 0;
        if (!session)
            open_list();
        screen(22);
    }
}

static void navigate(uint32 buttons, uint32 count)
{
    if (cursor >= count)
        cursor = 0;
    if (count > 1 && (buttons & 0x50))
    {
        cursor = (cursor + (buttons & 16 ? count - 1 : 1)) % count;
        audio_play_menu_sound(0);
    }
    if (buttons & 0x1000)
        audio_play_menu_sound(1);
    else if (buttons & 0x4008)
        audio_play_menu_sound(0);
}

static void capture(sint32 target)
{
    keyboard_focus = 0;
    typing = target;
    snprintf(original_text, sizeof(original_text), "%s", target == 1 ? "" : target == 2 ? room_name : password);
    online_transition(23);
    xport_text_capture(1);
    xport_text_receiver(text_input);
    pad_opening = 1;
    if (target == 1)
        chat[0] = 0;
    if (target == 2)
        room_name[0] = 0;
    if (target == 3)
        password[0] = 0;
}

static void cancel_text(void)
{
    if (typing == 2)
        snprintf(room_name, sizeof(room_name), "%.24s", original_text);
    if (typing == 3)
        snprintf(password, sizeof(password), "%.24s", original_text);
    stop_typing();
}

static void accept_text(void)
{
    if (typing == 1 && *chat && net_session_chat(session, chat) != NET_OK)
    {
        snprintf(pending_chat, sizeof(pending_chat), "%s", chat);
        chat_until = xport_frame() + 8 * FIELD_RATE;
    }
    stop_typing();
}

sint32 online_chat_editing(void)
{
    return typing == 1;
}

static void keyboard(uint32 buttons)
{
    static char cells[8][2];
    if (!typing)
    {
        online_transition(22);
        return;
    }
    char *text = typing == 1 ? chat : typing == 2 ? room_name : password;
    uint32 len = (uint32)strlen(text), limit = typing == 1 ? NET_SESSION_TEXT_LIMIT : 24u;
    if (keyboard_focus)
    {
        menu_nav.sel = menu_nav.prev = keyboard_focus - 1;
        keyboard_focus = 0;
    }
    char key = keys[menu_nav.sel];
    if (buttons & 0x1000)
    {
        audio_play_menu_sound(3);
        cancel_text();
        online_transition(22);
        return;
    }
    if ((buttons & 8) || ((buttons & 0x4000) && key == 'b'))
    {
        audio_play_menu_sound(1);
        accept_text();
        online_transition(22);
        return;
    }
    if (buttons & 0xc000)
    {
        audio_play_menu_sound(0);
        if ((buttons & 0x8000) || key == 'a')
        {
            if (len)
                text[--len] = 0;
        }
        else if (len < limit)
        {
            text[len++] = key;
            text[len] = 0;
            if (len == limit)
                menu_nav.sel = 29;
        }
    }
    uint32 lang = game_selection.language;
    menu_labels[LABEL_NAME_TITLE].text[lang] = typing == 1 ? "CHAT" : typing == 2 ? "SERVER NAME" : "PASSWORD";
    if (typing == 1)
    {
        static char input[NET_SESSION_TEXT_LIMIT + 2];
        for (uint32 i = 0; i < len; ++i)
            input[i] = text[i] >= 'a' && text[i] <= 'z' ? text[i] - 32 : text[i];
        input[len] = len < limit ? '-' : 0;
        input[len + 1] = 0;
        MENU_LABEL *label = menu_labels + LABEL_NET_INPUT;
        label->font = menu_text_half_width(2, input) > 222 ? 0 : 2;
        label->text[lang] = input;
        MENU_OBJECT *field = menu_objects.node + menu_nav.grp[1];
        field->size[0] = menu_text_half_width(label->font, input) * 2;
        field->size[1] = menu_fonts.row[label->font].cell_h + menu_fonts.row[label->font].baseline;
        return;
    }
    uint32 first = len > 8 ? len - 8 : 0;
    for (uint32 i = 0; i < 8; ++i)
    {
        uint32 pos = first + i;
        char c = pos < len ? (typing == 3 ? '*' : text[pos]) : pos == len && key < 'a' ? key : ' ';
        cells[i][0] = c >= 'a' && c <= 'z' ? c - 32 : c;
        menu_labels[LABEL_NAME_1 + i].text[lang] = cells[i];
        menu_objects.node[menu_nav.grp[0] + i].desc->content.gradient = pos < len ? name_cell_active : name_cell_empty;
        MENU_OBJECT *cell = menu_objects.node + menu_nav.grp[1] + i;
        menu_object_apply_flags(pos == len ? 8 : 512, cell);
    }
}

static void text_input(const XPORT_TEXT_FRAME *frame)
{
    if (!typing)
        return;
    char *text = typing == 1 ? chat : typing == 2 ? room_name : password;
    uint32 n = (uint32)strlen(text), limit = typing == 1 ? NET_SESSION_TEXT_LIMIT : 24;
    for (uint32 i = 0; i <= XPORT_TEXT_LIMIT; ++i)
    {
        if (frame->erase[i])
            keyboard_focus = 29;
        n = n > frame->erase[i] ? n - frame->erase[i] : 0;
        char c = frame->text[i];
        if (!c)
            break;
        const char *hit = strchr(keys, c >= 'a' && c <= 'z' ? c - 32 : c);
        if (hit)
            keyboard_focus = (uint32)(hit - keys) + 1;
        if (n < limit && c >= 32 && c < 127)
            text[n++] = c;
    }
    text[n] = 0;
    if (frame->action == XPORT_TEXT_ACCEPT)
        accept_text();
    else if (frame->action)
        cancel_text();
}

static void submit(uint32 index)
{
    source = index;
    session = sources[index];
    NET_SESSION_SETTINGS settings = {selected, LIMIT, 0, 0, fill, 1};
    uint32 resume = identity.source == source && !strcmp(identity.id, room_id) && !strcmp(identity.endpoint, source ? "lan" : directory_url()) ? identity.token : 0;
    sint32 result = session ? (creating == 1 ? net_session_create(session, room_name, password, &settings) : net_session_join(session, room_id, password, resume)) : NET_ERROR_STATE;
    if (result != NET_OK)
    {
        if (creating == 1 && !index && sources[1])
        {
            submit(1);
            return;
        }
        session = NULL;
        message("SERVER UNAVAILABLE");
        return;
    }
    admitting = 1;
    deadline = xport_frame() + FIELD_RATE * 15;
}

static void select_page(uint32 page)
{
    edit_screen = page;
    menu_flow.track_grp = game_selection.mode >= 3 ? 2 : 1;
    online_transition(page);
}

static void start_setup(void)
{
    previous = game_selection;
    editing = 1;
    game_selection = (GAME_SELECTION){mode(selected), 1, route(selected) % 15, car(selected), 0};
    select_page(4);
}

sint32 online_selecting(void)
{
    return editing;
}

static uint32 track_index;

uint32 online_track(uint32 buttons)
{
    uint32 first = game_selection.mode >= 3 ? 10 : 0;
    if (buttons == 1)
        return route(track_index);
    if (!buttons)
        track_index = (selected % ROUTES >= 10 && selected % ROUTES < 13) == (first != 0) ? selected % ROUTES : first;
    else if (first)
        track_index = 10 + (track_index - 10 + (buttons & 128 ? 2 : 1)) % 3;
    else
    {
        do
        {
            track_index = (track_index + (buttons & 128 ? ROUTES - 1 : 1)) % ROUTES;
        } while (track_index >= 10 && track_index < 13);
    }
    return route(track_index);
}

void online_selection_step(void)
{
    if (!editing)
        return;
    poll_sources();
    if (trace)
    {
        fprintf(trace, "SELECT %u %u %u %u %u %u\n", edit_screen, menu_flow.transition_ticks, menu_flow.action, game_selection.vehicle, game_selection.mode, game_selection.track);
        fflush(trace);
    }
    if (menu_flow.action == 0)
        return;
    sint32 back = menu_flow.action == 3;
    if (edit_screen == 4 && !back)
    {
        select_page(7);
        return;
    }
    if (edit_screen == 7)
    {
        select_page(back ? 4 : 3);
        return;
    }
    if (edit_screen == 3 && back)
    {
        select_page(7);
        return;
    }
    if (!back)
        selected = (game_selection.mode * CARS + game_selection.vehicle) * ROUTES + track_index;
    game_selection = previous;
    editing = 0;
    online_transition(22);
    cursor = 0;
    if (back)
        return;
    if (joined)
    {
        const NET_SESSION_VIEW *v = net_session_view(session);
        start_pending = 0;
        NET_SESSION_SETTINGS settings = v->room.settings;
        settings.stage = selected;
        ready = 0;
        if (net_session_configure(session, v->room.directory.name, NULL, &settings) != NET_OK)
            message("CANNOT CHANGE SETTINGS");
    }
    else
        submit(sources[1] && !net_session_directory_ready(sources[0]) ? 1 : 0);
}

// match the label and value columns on the audio screen
static void setting(uint32 y, sint32 active, const char *name, const char *value)
{
    uint32 font = menu_text_half_width(2, value) <= 113 ? 2 : 0;
    line(y, 2, active, "%s", name);
    menu_objects.node[row_count].desc->pos[0] = 0x000100E8;
    line(y + (font ? 0 : 6), font, 0, "%s", value);
    menu_objects.node[row_count].desc->pos[0] = 264;
}

static void form(uint32 buttons)
{
    sint32 create = creating == 1;
    navigate(buttons, create ? 4 : 2);
    line(27, 1, 0, "%s", create ? "CREATE SERVER" : room_name);
    if (create)
        setting(77, cursor == 0, "NAME", room_name);
    char mask[26] = {0};
    memset(mask, '*', strlen(password));
    setting(create ? 101 : 89, cursor == (create ? 1u : 0u), "PASSWORD", *mask ? mask : "NONE");
    if (create)
        setting(125, cursor == 2, "BOTS", fill ? "ON" : "OFF");
    line(create ? 161 : 137, 2, cursor == (create ? 3u : 1u), create ? "CONTINUE" : "JOIN");
    if (buttons & 0x1000)
    {
        creating = 0;
        online_transition(22);
        cursor = 0;
        return;
    }
    if (create && cursor == 2 && (buttons & 0x40a8))
    {
        fill = !fill;
        return;
    }
    if (!(buttons & 0x4008))
        return;
    if (create && cursor == 0)
        capture(2);
    else if (cursor == (create ? 1u : 0u))
        capture(3);
    else if (!create)
        submit(source);
    else if (!*room_name)
        message("ENTER A SERVER NAME");
    else
        start_setup();
}

static void browser(uint32 buttons)
{
    if (creating)
    {
        form(buttons);
        return;
    }
    const NET_SESSION_ROOM *rooms[2 * NET_SESSION_ROOMS];
    uint32 origin[2 * NET_SESSION_ROOMS], count = 0;
    for (uint32 i = 0; i < 2; ++i)
    {
        if (!sources[i])
            continue;
        const NET_SESSION_VIEW *v = net_session_view(sources[i]);
        for (uint32 j = 0; j < v->room_count; ++j)
        {
            const NET_SESSION_ROOM *room = v->rooms + j;
            if (!room->compatible || room->settings.maximum != LIMIT || !room->settings.join_in_progress)
                continue;
            uint32 k = 0;
            while (k < count && strcmp(rooms[k]->directory.id, room->directory.id))
                ++k;
            if (k < count)
                continue;
            rooms[count] = room;
            origin[count++] = i;
        }
    }
    navigate(buttons, count + 2);
    line(27, 1, 0, "ONLINE");
    uint32 visible = count > 4 ? 4 : count;
    uint32 top = 101 - visible * 12;
    line(top, 2, cursor == 0, "CREATE SERVER");
    line(top + 24, 2, cursor == 1, "REFRESH");
    if (!count && (!notice || xport_frame() >= notice_until))
        line(213, 0, 0, "NO SERVERS");
    uint32 first = cursor > 5 ? cursor - 5 : 0;
    for (uint32 i = first; i < count && i < first + 4; ++i)
    {
        const NET_ROOM_INFO *d = &rooms[i]->directory;
        line(top + 48 + 24 * (i - first), 2, cursor == i + 2, "%.24s  %u/%u", d->name, d->players, LIMIT);
        if (cursor == i + 2 && (!notice || xport_frame() >= notice_until))
            line(213, 0, 2, "%s  %s  %s", track(rooms[i]->settings.stage), menu_mode_names[mode(rooms[i]->settings.stage)], d->players >= LIMIT ? "FULL" : d->playing ? "RACING" : d->protected_room ? "LOCKED" : "");
    }
    if (buttons & 0x1000)
    {
        close_session();
        menu_session.attract_ticks = 1800;
        online_transition(21);
        return;
    }
    if (!(buttons & 0x4008))
        return;
    password[0] = 0;
    if (cursor == 0)
    {
        creating = 1;
        online_transition(22);
        selected = 0;
        fill = 1;
        snprintf(room_name, sizeof(room_name), "DR RACE %04u", (uint32)(xport_frame() % 10000));
    }
    else if (cursor == 1)
        open_list();
    else
    {
        const NET_ROOM_INFO *d = &rooms[cursor - 2]->directory;
        if (d->players >= LIMIT)
        {
            message("SERVER FULL");
            return;
        }
        source = origin[cursor - 2];
        snprintf(room_id, sizeof(room_id), "%s", d->id);
        snprintf(room_name, sizeof(room_name), "%.24s", d->name);
        creating = 2;
        cursor = 0;
        if (!d->protected_room)
            submit(source);
        else
            online_transition(22);
    }
}

typedef struct INPUT_FRAME
{
    uint32 serial, mask, command[LIMIT], check;
    uint32 first[LIMIT], first_check, changes, updates;
    uint32 forwarded[LIMIT], completed[LIMIT];
} INPUT_FRAME;

static INPUT_FRAME inputs[4];
static uint32 checksum, applied[LIMIT], seed, steps, first_check, first_input;
static uint32 edges[32], edge_head, edge_count, sampled;
static uint32 dropped, local_command, epoch;
static uint32 sent[LIMIT], pending_prior, submitted, sealed;
static uint32 handoff_tick, witness;
static INPUT_FRAME confirmed;
    #define PAIR_INPUT 0x40000000u
    #define SECOND_INPUT 0x20000000u
    #define CONFIRMED_FRAME 0x80000000u

static INPUT_FRAME *frame_for(uint32 serial)
{
    INPUT_FRAME *f = &inputs[serial % 4];
    if (f->serial != serial)
    {
        memset(f, 0, sizeof(*f));
        f->serial = serial;
    }
    return f;
}

// each reliable barrier carries both completed world checks, never a predicted input
static void receive(uint32 token, uint32 serial, uint32 input, uint32 check)
{
    uint32 replay = serial & CONFIRMED_FRAME;
    uint32 pair = serial & PAIR_INPUT, second = serial & SECOND_INPUT;
    serial &= ~(CONFIRMED_FRAME | PAIR_INPUT | SECOND_INPUT);
    uint32 index = serial % LIMIT;
    serial /= LIMIT;
    if (!match || index >= drivers || !serial || (second && !pair))
        return;
    uint32 bit = 1u << index;
    if (replay)
    {
        if (!hosting || tick != handoff_tick || serial != tick || (witness && witness != token))
            return;
        uint32 i = 0;
        while (i < drivers && driver_token[i] != token)
            ++i;
        if (i == drivers || (dropped & (1u << i)))
            return;
        witness = token;
        if (pair)
        {
            confirmed.first[index] = input;
            confirmed.command[index] = check;
            confirmed.changes |= bit;
        }
        else if (input == first_check && check == checksum)
            confirmed.mask = confirmed.changes;
        return;
    }
    if (hosting ? (driver_token[index] != token || index == slot || (dropped & bit)) : token != host_token)
        return;
    if (hosting && serial + 1 == tick && !pair)
    {
        INPUT_FRAME *prior = &inputs[serial % 4];
        if (prior->serial == serial && prior->first_check == input && prior->check == check && prior->mask == (1u << drivers) - 1)
            pending_prior |= bit;
        return;
    }
    if (serial < tick || serial > tick + 1 || (hosting && sealed && serial == tick))
        return;
    INPUT_FRAME *f = frame_for(serial);
    if (f->mask & bit)
        return;
    if (pair)
    {
        if (hosting && (input == DISCONNECTED || check == DISCONNECTED))
            return;
        if (second)
        {
            if (!(f->changes & bit))
            {
                for (uint32 i = 0; i < drivers; ++i)
                    f->forwarded[i] |= bit;
            }
            f->updates |= bit;
        }
        else if (f->changes & bit)
            return;
        f->first[index] = input;
        f->command[index] = check;
        f->changes |= bit;
        return;
    }
    if (!hosting && driver_token[index] != token)
        return;
    if (f->mask && (f->check != check || f->first_check != input))
        failed = 1;
    f->first_check = input;
    f->check = check;
    f->mask |= hosting ? bit : (1u << drivers) - 1;
}

static void begin_match(const NET_SESSION_VIEW *v)
{
    uint32 stage = v->room.settings.stage;
    stop_typing();
    drivers = 0;
    slot = LIMIT;
    host_token = v->room.directory.host;
    epoch = v->room.directory.epoch;
    memset(sent, 0, sizeof(sent));
    pending_prior = submitted = sealed = 0;
    hosting = host_token == v->token;
    for (uint32 i = 0; i < v->player_count; ++i)
    {
        const NET_SESSION_PLAYER *p = v->players + i;
        if (p->slot >= LIMIT || !p->ready)
            continue;
        if (p->token == v->token)
            slot = drivers;

        driver_generation[drivers] = net_session_connection(session, p->token);
        driver_token[drivers++] = p->token;
    }
    if (slot >= drivers || drivers < 2)
        return;
    field_size = v->room.settings.fill_bots ? 16 : drivers;
    match = v->match;
    if (trace)
        fprintf(trace, "START %u %u %u %u\n", match, slot, drivers, v->room.directory.epoch);
    seed = v->seed;
    steps = tick = failed = edge_head = edge_count = 0;
    sampled = local_command = 0xffff;
    memset(inputs, 0, sizeof(inputs));
    dropped = handoff_tick = 0;
    paused = 0;
    last_buttons = 0xffff;
    for (uint32 i = 0; i < drivers; ++i)
        applied[i] = 0xffff;
    deadline = xport_frame() + FIELD_RATE * 45;
    saved_settings = game_settings;
    saved_selection = game_selection;
    saved_options = race_options;
    saved_cheats = cheats;
    memcpy(saved_pad, pad_settings, sizeof(saved_pad));
    game_settings = settings_defaults;
    game_selection = (GAME_SELECTION){mode(stage), 1, route(stage), car(stage), 0};
    race_options = race_options_defaults;
    cheats = cheats_defaults;
    race_flow = race_flow_defaults;
    race_config = race_config_defaults;
    memset(pad_inputs, 0, sizeof(pad_inputs));
    for (uint32 i = 0; i < 2; ++i)
    {
        pad_settings[i] = pad_settings_defaults[i];
        race_paints[i] = vehicle_paints[i] + game_selection.vehicle;
    }
    srandPSX(seed);
    menu_flow.race_requested = 1;
}

static sint32 chat_clearance;

// the ordering table draws the panel behind its lettering
static void chat_strip(POLY_G4 *p, sint32 x, sint32 y, sint32 w, sint32 h, sint32 slope, uint32 left, uint32 right)
{
    setPolyG4(p);
    for (uint32 i = 0; i < 4; ++i)
    {
        POINT_C *vertex = p->p + i;
        uint32 color = (i & 1) ? right : left;
        vertex->xy.x = (sint16)(x + ((i & 1) ? w : 0) - (i == 3 ? slope : 0));
        vertex->xy.y = (sint16)(y + ((i & 2) ? h : 0));
        vertex->rgbc.r = (uint8)(color >> 16);
        vertex->rgbc.g = (uint8)(color >> 8);
        vertex->rgbc.b = (uint8)color;
    }
    AddPrim(frame_state.current->ot, p);
}

sint32 online_chat_draw(sint32 x)
{
    if (!session || !joined || !chat_clearance)
        return 0;
    const NET_SESSION_VIEW *v = net_session_view(session);
    sint32 bottom = notice && xport_frame() < notice_until ? 201 : 226;
    sint32 capacity = (bottom - chat_clearance - 6) / 14;
    NET_SESSION_CHAT lines[5];
    if (capacity > 5)
        capacity = 5;

    // keep the newest complete messages and wrap before the chat button
    sint32 rows = 0;
    for (uint32 n = v->chat_count; n && rows < capacity; --n)
    {
        NET_SESSION_CHAT item = v->chat[n - 1];
        menu_letters(item.text);
        if (menu_text_half_width(0, item.text) > 132)
        {
            if (rows + 2 > capacity)
                break;
            lines[rows] = item;
            size_t end = strlen(item.text);
            while (end && menu_text_half_width(0, item.text) > 132)
            {
                item.text[--end] = 0;
            }
            char *space = strrchr(item.text, ' ');
            if (space && space - item.text >= 8)
            {
                *space = 0;
                end = space - item.text + 1;
            }
            char *tail = lines[rows++].text;
            memmove(tail, tail + end, strlen(tail + end) + 1);
        }
        lines[rows++] = item;
    }
    if (!rows)
        return 0;

    sint32 top = bottom - rows * 14 - 6;
    uint32 previous = 0;
    for (sint32 i = 0; i < rows; ++i)
    {
        NET_SESSION_CHAT *item = lines + rows - 1 - i;
        sint32 y = top + 4 + 14 * i;
        if (previous != item->author)
        {
            menu_letters(item->name);
            size_t len = strlen(item->name);
            while (len && menu_text_half_width(0, item->name) > 47)
            {
                item->name[--len] = 0;
            }
            menu_font_set_color(2);
            menu_text_draw(0, x + 28, y, item->name);
            previous = item->author;
        }
        menu_font_set_color(0);
        menu_text_draw(0, x + 142, y, item->text);
    }

    POLY_G4 *panel = menu_object_packets.chat[frame_state.buffer_index];
    sint32 height = bottom - top;
    chat_strip(panel, x + 16, top, 480, 1, 0, 0x699AC5, 0x233956);
    chat_strip(panel + 1, x + 130, top + 3, 1, height - 6, 0, 0x47638A, 0x47638A);
    chat_strip(panel + 2, x + 16, top, 114, height, 0, 0x162848, 0x0F1935);
    chat_strip(panel + 3, x + 16, top, 480, 226 - top, 8, 0x0C1733, 0x030819);
    return 1;
}

static void identify(const NET_SESSION_VIEW *v, sint32 requested)
{
    char name[17];
    snprintf(name, sizeof(name), "DRIVER %04u", v->token % 10000);
    if (net_session_select(session, car(selected), name, requested) == NET_OK)
        ready = requested;
}

static void lobby(const NET_SESSION_VIEW *v, uint32 buttons)
{
    const NET_ROOM_INFO *d = &v->room.directory;
    sint32 host = d->host == v->token;
    uint32 stage = v->room.settings.stage;
    if (*pending_chat)
    {
        if (net_session_chat(session, pending_chat) == NET_OK)
            pending_chat[0] = 0;
        else if (xport_frame() > chat_until)
        {
            pending_chat[0] = 0;
            message("MESSAGE NOT SENT");
        }
    }
    if (!d->playing)
        completed = v->match;
    else
        start_pending = 0;
    sint32 lost_host = lobby_host == v->token && !host;
    if (lobby_host != d->host)
    {
        if (lobby_host && host)
            message("YOU ARE HOST");
        lobby_host = d->host;
        cursor = start_pending = 0;
    }
    if (!joined || (!d->playing && (selected != stage || fill != v->room.settings.fill_bots || returning)))
    {
        joined = 1;
        cursor = ready = start_pending = 0;
        selected = stage;
        fill = v->room.settings.fill_bots;
        if (!d->playing)
            returning = 0;
        identify(v, host && !d->playing && !v->busy);
    }
    else if (lost_host && !d->playing)
        identify(v, 0);
    // acknowledge the confirmed selection and the returning founder only in the lobby
    if (!d->playing && !v->busy && !ready && (host || (v->token == d->founder && v->revision)))
        identify(v, 1);
    if (d->playing && v->match && v->seed && !returning && v->match != completed)
    {
        for (uint32 i = 0; i < v->player_count; ++i)
        {
            const NET_SESSION_PLAYER *p = v->players + i;
            if (p->token == v->token && p->slot < LIMIT && p->ready && ready)
            {
                begin_match(v);
                if (match)
                    return;
            }
        }
    }
    if (host && d->playing && (returning || !ready))
        net_session_end_commands(session, v->match);
    if (buttons & 0x8000)
    {
        capture(1);
        buttons = 0;
    }
    if (host && start_pending && !d->playing && !v->busy)
    {
        if (v->player_count < 2)
            start_pending = 0;
        else if (ready && net_session_can_start(session))
        {
            start_pending = 0;
            if (net_session_start(session) == NET_OK)
                notice = NULL;
            else
                message("PLEASE WAIT");
        }
    }
    navigate(buttons, host && !d->playing ? 3 : 1);
    line(27, 1, 0, "%.22s", d->name);
    line(46, 0, 2, "%s   %s%s   %s", menu_mode_names[mode(stage)], track(stage), route(stage) >= 15 ? " REV" : "", menu_vehicle_names[car(stage)]);
    for (uint32 i = 0; i < v->player_count; i += 2)
    {
        sint32 pair = i + 1 < v->player_count;
        for (uint32 j = 0; j < 2 && i + j < v->player_count; ++j)
        {
            const NET_SESSION_PLAYER *p = v->players + i + j;
            sint32 owner = p->token == d->host;
            const char *status = d->playing ? (p->slot < LIMIT ? "RACING" : "WAIT") : !owner && p->ready ? "READY" : "";
            line(62 + i * 7, 0, owner ? 2 : 0, "%s%.11s  %s", owner ? "*" : "", p->name, status);
            if (pair)
                menu_objects.node[row_count].desc->pos[0] = j ? 284 : 64;
        }
    }
    uint32 rows = (v->player_count + 1) / 2;
    uint32 top = rows > 1 ? 93 + (rows - 2) * 14 : 89;
    uint32 bottom = top;
    if (!d->playing)
    {
        if (host)
        {
            line(top, 2, !cursor, "START RACE");
            line(top + 24, 2, cursor == 1, "SETTINGS");
            line(top + 48, 2, cursor == 2, "BOTS %s", fill ? "ON" : "OFF");
            bottom += 48;
        }
        else
        {
            line(top, 2, 1, ready ? "NOT READY" : "READY");
            line(top + 24, 0, 2, "BOTS %s", fill ? "ON" : "OFF");
            bottom += 24;
        }
    }
    else
        line(top, 1, 2, "RACE IN PROGRESS");
    chat_clearance = bottom + 23;
    menu_chat_hint(v->chat_count && (!notice || xport_frame() >= notice_until) ? 218 : 213);
    if (buttons & 0x1000)
    {
        leaving = net_session_leave(session) == NET_OK;
        deadline = xport_frame() + 5 * FIELD_RATE;
        return;
    }
    if (d->playing || (v->busy && v->starting) || !(buttons & 0x4008))
        return;
    if (!cursor)
    {
        if (trace)
            fprintf(trace, "ACTION %u %u %u\n", host, v->starting, v->busy);
        if (host && v->player_count < 2)
        {
            message("WAITING FOR DRIVERS");
            return;
        }
        if (host)
        {
            start_pending = 1;
            if (!net_session_can_start(session))
                message("WAITING FOR DRIVERS");
        }
        else
            identify(v, !ready);
    }
    else if (host && cursor == 1)
    {
        start_pending = 0;
        start_setup();
    }
    else if (host && cursor == 2)
    {
        start_pending = 0;
        NET_SESSION_SETTINGS settings = v->room.settings;
        settings.fill_bots = !fill;
        if (net_session_configure(session, d->name, NULL, &settings) != NET_OK)
            message("PLEASE WAIT");
    }
}

void online_menu(void)
{
    uint32 buttons = release_buttons || menu_flow.transition_ticks ? 0 : pad_inputs[0].pressed;
    if (!pad_inputs[0].buttons)
        pad_opening = 0;
    if (menu_flow.scr == 23)
    {
        if (session)
        {
            net_session_poll(session);
            const NET_SESSION_VIEW *v = net_session_view(session);
            if (!v->admitted || (ready && v->room.directory.playing))
                stop_typing();
        }
        keyboard(pad_opening ? 0 : buttons);
        return;
    }
    row_count = 0;
    chat_clearance = 0;
    menu_objects.cursor_visible = 0;
    for (uint32 i = 0; i < 16; ++i)
        menu_objects.node[i].blink = 0x8000;
    menu_chat_hint(0);
    if (!pad_inputs[0].buttons)
        release_buttons = 0;
    poll_sources();
    const NET_SESSION_VIEW *v = session ? net_session_view(session) : NULL;
    if (leaving)
    {
        if (!v || !v->admitted || xport_frame() >= deadline)
            open_list();
        else
            line(110, 1, 0, "LEAVING SERVER");
        return;
    }
    if (admitting)
    {
        if (v && v->admitted)
        {
            admitting = creating = 0;
            password[0] = 0;
            remember_member(v);
            net_session_command_receiver(session, receive);
            if (sources[1 - source])
                net_session_close(sources[1 - source]);
            sources[1 - source] = NULL;
            if (!menu_flow.transition_ticks)
            {
                online_transition(22);
                return;
            }
        }
        else
        {
            line(100, 1, 0, creating == 1 ? "CREATING" : "JOINING");
            if (buttons & 0x1000)
            {
                open_list();
                return;
            }
            if (!v || !v->busy || xport_frame() >= deadline)
            {
                admitting = 0;
                if (creating == 1 && source == 0 && sources[1])
                {
                    // a lost reply can still leave a live room
                    open_list();
                    message("CHECK SERVER LIST");
                }
                else
                {
                    message(v && v->error[0] ? "CHECK PASSWORD OR SERVER" : "SERVER UNAVAILABLE");
                    session = NULL;
                }
            }
            return;
        }
    }
    if (v && v->admitted)
    {
        if (!v->room.compatible || v->room.settings.maximum != LIMIT || !v->room.settings.join_in_progress || v->room.settings.stage >= STAGES)
        {
            message("INCOMPATIBLE SERVER");
            open_list();
            return;
        }
        lobby(v, buttons);
    }
    else if (joined)
    {
        open_list();
        return;
    }
    else
        browser(buttons);
    if (menu_flow.scr != 22)
        return;
    if (trace && joined && v && !menu_flow.transition_ticks)
        fprintf(trace, "OWNER %u %u %u\n", v->token == v->room.directory.host, v->room.directory.epoch, v->player_count);
    if (trace)
    {
        uint32 rooms = 0;
        for (uint32 i = 0; i < 2; ++i)
        {
            if (sources[i])
                rooms += net_session_view(sources[i])->room_count;
        }
        fprintf(trace, "UI %u %u %u %u %u %u %u %u %u %d %u %d %d %d\n", cursor, joined, rooms, v ? v->player_count : 0, ready, selected, v ? v->busy : 0, v ? v->chat_count : 0, v ? v->room.directory.playing : 0, typing, (uint32)strlen(chat), creating, fill, source);
        fflush(trace);
    }
    if (notice && xport_frame() < notice_until)
        line(213, 0, 2, "%s", notice);
}

void online_end(void)
{
    if (!match)
        return;
    game_settings = saved_settings;
    game_selection = saved_selection;
    race_options = saved_options;
    cheats = saved_cheats;
    memcpy(pad_settings, saved_pad, sizeof(saved_pad));
    completed = match;
    match = 0;
    menu_session.skip_menu = 0;
    ready = 0;
    release_buttons = returning = quick = 1;
    message(failed ? "RACE INTERRUPTED" : "RACE ENDED");
}

static uint32 world_check(uint32 kind, uint32 scene)
{
    uint32 value = kind * 4096 + scene;
    if (kind == FRAME_SINGLE)
    {
        value ^= race_clock.tick;
        for (uint32 i = 0; i < race_config.vehicle_count; ++i)
        {
            value = value * 16777619u ^ (uint16)vehicle_damage[i].total;
            for (uint32 j = 0; j < 3; ++j)
            {
                value = value * 16777619u ^ vehicle_position[i].bits[j];
                value = value * 16777619u ^ vehicle_velocity[i].bits[j];
            }
        }
    }
    return value;
}

static uint32 sample(void)
{
    const uint8 *p = pad_packet_bytes[0];
    if (p[0])
        return 0xffff;
    uint32 input = p[2] | ((uint32)p[3] << 8);
    if (p[1] == 0x73)
        input |= 0x80000000u | ((uint32)p[6] << 16) | ((uint32)(p[5] >> 1) << 24);
    return input;
}

static void unpack(uint32 player, uint32 input)
{
    uint8 *p = pads[player];
    p[0] = 0;
    p[1] = input >> 31 ? 0x73 : 0x41;
    p[2] = (uint8)input;
    p[3] = (uint8)(input >> 8);
    p[5] = (uint8)(input >> 23) & 254;
    p[6] = (uint8)(input >> 16);
}

uint32 online_field_size(void)
{
    return field_size;
}

sint32 online_driver(uint32 player)
{
    return match && player < drivers;
}

void online_drive(void)
{
    PAD_INPUT saved = pad_inputs[0];
    uint16 command = race_input.commands[0];
    for (uint32 i = 0; i < drivers; ++i)
    {
        PAD_INPUT *p = &pad_inputs[0];
        uint32 raw = applied[i], axis = (raw >> 23) & 254;
        p->buttons = (uint16)~raw;
        p->type = raw >> 31 ? 0x7000 : 0x4000;
        p->steering = (raw >> 16) & 255;
        p->acceleration = p->brake_mask ? (p->buttons & p->acceleration_mask ? 256 : 0) : (axis < 128 ? (128 - axis) * 2 : 0);
        p->brake = p->brake_mask ? (p->buttons & p->brake_mask ? 256 : 0) : (axis >= 128 ? (axis - 127) * 2 : 0);
        race_input_encode(0);
        race_input_apply(i, 0);
    }
    pad_inputs[0] = saved;
    race_input.commands[0] = command;
}

const char *online_pause_label(void)
{
    if (!match || !paused)
        return NULL;
    return paused == 1 ? "CONTINUE" : hosting ? "END RACE" : "RETURN TO LOBBY";
}

sint32 online_finished(void)
{
    uint32 active = 0, alive = 0;
    for (uint32 i = 0; i < field_size; ++i)
    {
        if ((vehicle_damage[i].flags & 1) || (i < drivers && applied[i] == DISCONNECTED))
            continue;
        ++alive;
        if (i < drivers && !race_flow.standings[i].finished)
            ++active;
    }
    return !active || (game_selection.mode == 3 && alive <= 1);
}

static sint32 abort_match(void)
{
    failed = 1;
    race_flow.skip_results = race_flow.exit_single = 1;
    race_flow.repeat_requested = race_flow.replay_requested = 0;
    if (trace)
    {
        fprintf(trace, "EXIT %u\n", tick);
        fflush(trace);
    }
    return 0;
}

// send edges in order even when both transitions fall in the same 15 Hz interval
static sint32 send_changes(INPUT_FRAME *f, uint32 peer)
{
    uint32 mask = f->changes & ~(1u << peer);
    if (!hosting)
        mask &= 1u << slot;
    for (uint32 phase = 0; phase < 2; ++phase)
    {
        uint32 *sent_mask = phase ? f->completed + peer : f->forwarded + peer;
        uint32 pending = mask & ~*sent_mask;
        if (phase)
            pending &= f->updates;
        for (uint32 i = 0; pending && i < drivers; ++i)
        {
            uint32 bit = 1u << i;
            if (!(pending & bit))
                continue;
            uint32 id = PAIR_INPUT | (phase ? SECOND_INPUT : 0) | (f->serial * LIMIT + i);
            uint32 value = phase ? f->command[i] : f->first[i];
            if (net_session_command_send(session, driver_token[peer], match, id, f->first[i], value) != NET_OK)
                return 0;
            *sent_mask |= bit;
            pending &= ~bit;
        }
    }
    return 1;
}

static void flush_changes(INPUT_FRAME *f)
{
    if (!f->changes)
        return;
    for (uint32 i = 0; i < drivers; ++i)
    {
        if (i != slot && !(dropped & (1u << i)) && (hosting || driver_token[i] == host_token))
            send_changes(f, i);
    }
}

static sint32 send_frame(uint32 peer, INPUT_FRAME *f, uint32 *cursor, sint32 full)
{
    uint32 token = driver_token[peer], base = f->serial * LIMIT;
    if (full)
    {
        while (*cursor < drivers)
        {
            uint32 i = *cursor;
            if (net_session_command_send(session, token, match, PAIR_INPUT | SECOND_INPUT | (base + i), f->first[i], f->command[i]) != NET_OK)
                return 0;
            ++*cursor;
        }
    }
    else if (!send_changes(f, peer))
        return 0;
    if (*cursor <= drivers && net_session_command_send(session, token, match, base + slot, f->first_check, f->check) != NET_OK)
        return 0;
    *cursor = drivers + 1;
    return 1;
}

static void submit_input(void)
{
    if (!witness && tick == handoff_tick && tick > 1)
    {
        const INPUT_FRAME *prior = &inputs[(tick - 1) % 4];
        uint32 base = CONFIRMED_FRAME | ((tick - 1) * LIMIT);
        while (submitted < drivers)
        {
            uint32 id = PAIR_INPUT | (base + submitted);
            if (net_session_command_send(session, host_token, match, id, prior->first[submitted], prior->command[submitted]) != NET_OK)
                return;
            ++submitted;
        }
        if (submitted == drivers)
        {
            if (net_session_command_send(session, host_token, match, base + slot, prior->first_check, prior->check) != NET_OK)
                return;
            submitted = 0;
            witness = 1;
        }
    }
    for (uint32 i = 0; i < drivers; ++i)
    {
        if (driver_token[i] == host_token)
            send_frame(i, frame_for(tick), &submitted, 0);
    }
}

// the elected driver continues with the last input sampled before the handoff
static sint32 driver_connected(uint32 index)
{
    return driver_generation[index] && driver_generation[index] == net_session_connection(session, driver_token[index]);
}

static sint32 change_host(const NET_SESSION_VIEW *v)
{
    uint32 next = v->room.directory.host;
    uint32 i = 0;
    while (i < drivers && driver_token[i] != next)
        ++i;
    if (i == drivers || !driver_connected(i))
        return 0;
    epoch = v->room.directory.epoch;
    host_token = next;
    hosting = next == v->token;
    lobby_host = next;
    handoff_tick = tick;
    memset(&confirmed, 0, sizeof(confirmed));
    witness = 0;
    memset(sent, 0, sizeof(sent));
    pending_prior = submitted = sealed = 0;
    if (tick)
    {
        INPUT_FRAME *f = frame_for(tick);
        memset(f, 0, sizeof(*f));
        f->serial = tick;
        f->first_check = first_check;
        f->check = checksum;
        f->first[slot] = first_input;
        f->command[slot] = local_command;
        f->changes = f->updates = 1u << slot;
        if (hosting)
        {
            f->mask = 1u << slot;
            f->command[slot] = local_command;
            for (i = 0; i < drivers; ++i)
            {
                if (applied[i] == DISCONNECTED || !driver_connected(i))
                    dropped |= 1u << i;
            }
        }
        deadline = xport_frame() + FIELD_RATE * (hosting ? 6 : 12);
    }
    if (trace)
    {
        fprintf(trace, "HANDOFF %u %u %u\n", tick, epoch, hosting);
        fflush(trace);
    }
    return 1;
}

sint32 online_step(uint32 kind, uint32 scene)
{
    net_session_poll(session);
    const NET_SESSION_VIEW *v = net_session_view(session);
    uint32 raw = sample();
    uint32 pressed = last_buttons & ~raw;
    last_buttons = raw;
    if (pressed & 8)
        paused = paused ? 0 : 1;
    if (paused)
    {
        if (pressed & 0x50)
            paused = 3 - paused;
        if (pressed & 0x4000)
        {
            if (paused == 2)
                return abort_match();
            paused = 0;
        }
        if (pressed & 0x1000 && (raw & 8))
            paused = 0;
        if ((raw & 0x1008) != 0)
            raw = 0xffff;
    }
    if (failed || !v->admitted || v->match != match || !v->room.directory.playing || !(raw & 0x1008))
        return abort_match();
    // retain transitions sampled while the preceding barrier is blocked
    if ((raw ^ sampled) & 0x8000ffffu)
    {
        if (edge_count == 32)
            return abort_match();
        edges[(edge_head + edge_count++) % 32] = raw;
    }
    sampled = raw;
    sint32 second = steps & 1;
    if (!second && (v->room.directory.host != host_token || v->room.directory.epoch != epoch) && !change_host(v))
        return abort_match();
    if (second)
    {
        if (tick)
            memcpy(applied, frame_for(tick)->command, sizeof(applied));
    }
    else if (!tick)
    {
        net_session_loaded(session, match);
        if (!v->prepared)
            return xport_frame() > deadline ? abort_match() : 0;
    }
    else
    {
        INPUT_FRAME *f = frame_for(tick);
        // repair a one-step handoff gap outside the receive callback
        for (uint32 i = 0; pending_prior && i < drivers; ++i)
        {
            if (!(pending_prior & (1u << i)))
                continue;
            if (!send_frame(i, &inputs[(tick - 1) % 4], &sent[i], 1) && xport_frame() <= deadline)
                return 0;
            sent[i] = 0;
            pending_prior &= ~(1u << i);
        }
        if (hosting && !sealed && tick == handoff_tick && confirmed.mask == (1u << drivers) - 1)
        {
            if (confirmed.command[slot] != local_command)
                return abort_match();
            if (confirmed.first[slot] != first_input)
                return abort_match();
            memcpy(f->first, confirmed.first, sizeof(f->first));
            memcpy(f->command, confirmed.command, sizeof(f->command));
            f->changes = confirmed.mask;
            f->mask = confirmed.mask;
        }
        else if (hosting && !sealed)
        {
            for (uint32 i = 0; i < drivers; ++i)
            {
                if (i == slot)
                    continue;
                uint32 bit = 1u << i;
                if (!driver_connected(i) || (!(f->mask & bit) && xport_frame() > deadline))
                    dropped |= bit;
                if (dropped & bit)
                {
                    if (applied[i] != DISCONNECTED && f->command[i] != DISCONNECTED)
                    {
                        // supersede any edge already forwarded before the disconnect
                        if (f->changes & bit)
                        {
                            f->updates |= bit;
                            for (uint32 j = 0; j < drivers; ++j)
                                f->completed[j] &= ~bit;
                        }
                        f->changes |= bit;
                    }
                    f->first[i] = f->command[i] = DISCONNECTED;
                    f->mask |= bit;
                }
            }
        }
        else if (!hosting && submitted <= drivers)
            submit_input();
        if (f->mask != (1u << drivers) - 1)
        {
            if (hosting)
                flush_changes(f);
            return !hosting && xport_frame() > deadline ? abort_match() : 0;
        }
        for (uint32 i = 0; i < drivers; ++i)
        {
            if (!(f->changes & (1u << i)))
                f->first[i] = f->command[i] = applied[i];
        }
        if (f->first_check != first_check || f->check != checksum || f->first[slot] != first_input || f->command[slot] != local_command)
            return abort_match();
        if (hosting)
        {
            sealed = 1;
            for (uint32 j = 0; j < drivers; ++j)
            {
                if (j == slot || (dropped & (1u << j)))
                    continue;
                if (!send_frame(j, f, &sent[j], tick == handoff_tick))
                {
                    if (xport_frame() <= deadline)
                        return 0;
                    dropped |= 1u << j;
                }
            }
        }
        else
        {
            // only a complete frame matching the local world qualifies for recovery
            sint32 result = net_session_command_confirmed(session, match, steps);
            if (trace && (tick == 2 || tick == handoff_tick + 1))
            {
                NET_STATS stats;
                sint32 relay = net_session_peer_stats(session, host_token, &stats) == NET_OK ? stats.relay : -1;
                fprintf(trace, "REPLICA %u %u %d %d\n", tick, epoch, result, relay);
            }
        }
        memcpy(applied, f->first, sizeof(applied));
    }
    unpack(0, applied[slot]);
    unpack(1, 0xffff);
    INPUT_FRAME *next = frame_for(tick + 1);
    uint32 bit = 1u << slot;
    if (edge_count)
    {
        raw = edges[edge_head];
        edge_head = (edge_head + 1) % 32;
        --edge_count;
    }
    // sample axes every third 30 Hz step without shifting the schedule on edges
    else if ((steps + 1) % 3)
        raw = second ? first_input : local_command;
    if (!second)
    {
        first_check = world_check(kind, scene);
        next->first[slot] = next->command[slot] = first_input = raw;
        if (raw != local_command)
            next->changes |= bit;
        flush_changes(next);
    }
    else
    {
        checksum = world_check(kind, scene);
        next->command[slot] = local_command = raw;
        if (raw != first_input)
        {
            if (!(next->changes & bit))
            {
                for (uint32 i = 0; i < drivers; ++i)
                    next->forwarded[i] |= bit;
            }
            next->changes |= bit;
            next->updates |= bit;
        }
        ++tick;
        if (hosting)
        {
            sealed = 0;
            memset(sent, 0, sizeof(sent));
            if (next->mask && (next->check != checksum || next->first_check != first_check))
                return abort_match();
            next->mask |= bit;
            next->first_check = first_check;
            next->check = checksum;
            flush_changes(next);
        }
        else
        {
            next->first_check = first_check;
            next->check = checksum;
            submitted = 0;
            submit_input();
        }
        deadline = xport_frame() + FIELD_RATE * (hosting ? 5 : 18);
    }
    ++steps;
    srandPSX(seed + steps);
    if (trace)
    {
        if (drivers == 2 && !(steps % 60))
        {
            NET_STATS stats;
            if (net_session_peer_stats(session, driver_token[slot ^ 1], &stats) == NET_OK)
                fprintf(trace, "NET %u %u %u %u %u %d\n", steps, (uint32)xport_frame(), (uint32)stats.sent_messages, (uint32)stats.sent_bytes, (uint32)stats.received_bytes, stats.relay);
        }
        if (kind == FRAME_SINGLE && !(steps % 15))
        {
            fprintf(trace, "VIEW %u %u %d %d %d %d %d %d\n", steps, slot, vehicle_damage[slot].total, vehicle_damage[slot].displayed, vehicle_damage[slot].limit, vehicle_damage[0].total, vehicle_position[slot].x, vehicle_position[0].x);
        }
        fprintf(trace, "STEP %u %u %08x %u %u %u", steps, kind, second ? checksum : first_check, slot, drivers, race_config.vehicle_count);
        for (uint32 i = 0; i < drivers; ++i)
            fprintf(trace, " %04x", applied[i]);
        fprintf(trace, "\n");
        fflush(trace);
    }
    return 1;
}
#endif
