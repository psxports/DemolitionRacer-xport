#include "game.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "psx_gpu.h"

CARD_DIALOG card_dialog;

static sint32 card_is_full(uint32 index)
{
    uint32 count;
    for (count = 0; count < 15; ++count)
    {
        if (card_dialog.directory[index].blocks[count].kind == 0)
            return 0;
    }
    return 1;
}

static uint32 card_save_count(uint32 index)
{
    uint32 count = 0, i;
    for (i = 0; i < 15; ++i)
    {
        if (card_dialog.directory[index].blocks[i].kind == 1)
            ++count;
    }
    return count;
}

static uint32 card_read_directory(uint32 card_slot)
{
    CARD_DIRECTORY *directory = &card_dialog.directory[card_slot];
    uint32 slot, used = 0;
    uint8 entry[40];
    for (slot = 0; slot < 15; ++slot)
    {
        CARD_BLOCK *block = &directory->blocks[slot];
        block->filename[0] = 0;
        block->label[0] = 0;
        block->kind = 0;
        block->first = (uint16)slot;
    }
    if (!firstfile(card_slot ? "bu10:*" : "bu00:*", entry))
        return card_slot << 4;
    do
    {
        uint32 first = used;
        CARD_BLOCK *block;
        if (used >= 15)
            break;
        block = &directory->blocks[used++];
        memcpy(block->filename, entry, 20);
        block->filename[20] = 0;
        block->first = (uint16)first;
        if (strncmp(block->filename, "BASLUS-00969", 12))
        {
            sint32 file_bytes;
            memcpy(&file_bytes, entry + 24, sizeof(file_bytes));
            sint32 blocks = file_bytes / 8192;
            sint32 i;
            block->kind = 2;
            memcpy(block->label, "USED", 5);
            for (i = 1; i < blocks && used < 15; ++i)
            {
                CARD_BLOCK *continuation = &directory->blocks[used++];
                continuation->kind = 2;
                continuation->first = (uint16)first;
            }
        }
        else
        {
            memcpy(block->label, entry + 12, 8);
            block->label[8] = 0;
            block->kind = 1;
        }
    } while (nextfile(entry));
    return 0;
}

static uint32 card_probe(uint32 port)
{
    uint32 state = 3, event, selection;
    _card_info((sint32)(port << 4));
    for (;;)
    {
        if (TestEvent((sint32)card_dialog.software_event[0]) == 1)
        {
            state = 0;
            break;
        }
        if (TestEvent((sint32)card_dialog.software_event[1]) == 1)
        {
            state = 1;
            break;
        }
        if (TestEvent((sint32)card_dialog.software_event[2]) == 1)
        {
            state = 2;
            break;
        }
        if (TestEvent((sint32)card_dialog.software_event[3]) == 1)
            break;
    }
    if (state - 1 < 2)
    {
        return 0;
    }
    if (state == 3)
    {
        for (event = 0; event < 4; ++event)
        {
            TestEvent((sint32)card_dialog.hardware_event[event]);
        }
        _new_card();
        psx_bios_card_write_guest(port << 4, 63, 0);
        while (TestEvent((sint32)card_dialog.hardware_event[0]) != 1 && TestEvent((sint32)card_dialog.hardware_event[1]) != 1 && TestEvent((sint32)card_dialog.hardware_event[2]) != 1 && TestEvent((sint32)card_dialog.hardware_event[3]) != 1)
        {
        }
    }
    for (event = 0; event < 4; ++event)
    {
        TestEvent((sint32)card_dialog.software_event[event]);
    }
    psx_bios_card_load_guest(port << 4);
    for (;;)
    {
        selection = 0;
        if (TestEvent((sint32)card_dialog.software_event[0]) == 1)
            break;
        selection = 1;
        if (TestEvent((sint32)card_dialog.software_event[1]) == 1)
            break;
        selection = 2;
        if (TestEvent((sint32)card_dialog.software_event[2]) == 1)
            break;
        selection = 3;
        if (TestEvent((sint32)card_dialog.software_event[3]) == 1)
            break;
    }
    if (selection == 0)
    {
        card_dialog.directory[port].present = 1;
        card_dialog.directory[port].formatted = 1;
    }
    if (selection == 3)
    {
        card_dialog.directory[port].present = 1;
        card_dialog.directory[port].formatted = 0;
    }
    card_read_directory(port);
    return 1;
}

const char *const card_yes[5] = {"YES", "OUI", "Sv", "JA", "Ss"};
const char *const card_no[5] = {"NO", "NON", "NO", "NEIN", "NO"};
static const char *const card_unformatted[5] = {"MEMORY CARD 1 UNFORMATTED.", "NOT TRANSLATED", "", "NOT TRANSLATED", "NOT TRANSLATED"};
static const char *const card_format_prompt[5] = {"FORMAT MEMORY CARD ?", "FORMATER CARTE MEMOIRE ?", "rFORMATEAR LA TARJETA DE MEMORIA?", "SPEICHERKARTE FORMATIEREN?", "FORMATTI LA MEMORY CARD?"};
static const char *const card_formatting[5] = {"FROMATTING MEMORY CARD 1", "FORMATAGE CARTE MEMOIRE.", "FORMATEANDO LA TARJETA DE MEMORIA", "SPEICHERKARTE WIRD FORMATIERT.", "FORMATTAZIONE MEMORY CARD"};
static const char *const card_formatted[5] = {"MEMORY CARD FORMATTED", "CARTE MEMOIRE FORMATEE", "TARJETA DE MEMORIA FORMATEADA", "FORMATIERTE SPEICHERKARTE", "MEMORY CARD FORMATTATA"};
static const char *const card_format_error[5] = {"FORMAT ERROR", "ERREUR DE FORMATAGE", "ERROR DE FORMATO", "FORMATIERUNGSFEHLER", "ERRORE DI FORMATTAZIONE"};
static const char *const card_overwrite[5] = {"OVERWRITE DEMOLITION RACER BLOCK", "REMPLACER BLOC COUREUR DEMOLITION", "BORRAR BLOCK DEMOLITION RACER", "BLOCK CHAOS-RENNFAHRER uBERSCHREIBEN", "SOVRASCRIVI IL BLOCCO DI DEMOLITION RACER"};
static const char *const card_load_prompt[5] = {"LOADING GAME", "CHARGEMENT PARTIE", "CARGANDO PARTIDA", "SPIEL WIRD GELADEN", "CARICAMENTO PARTITA"};
static const char *const card_loading[5] = {"LOADING GAME", "CHARGEMENT PARTIE", "CARGANDO PARTIDA", "SPIEL WIRD GELADEN", "CARICAMENTO PARTITA"};
static const char *const card_loaded[5] = {"GAME LOADED", "PARTIE CHARGEE", "PARTIDA CARGADA", "SPIEL GELADEN", "PARTITA CARICATA"};
static const char *const card_load_error[5] = {"COULD NOT LOAD BLOCK", "IMPOSSIBLE DE CHARGER BLOC", "NO SE PUDO CARGAR EL BLOCK", "BLOCK KONNTE NICHT GELADEN WERDEN", "IMPOSSIBILE CARICARE IL BLOCCO"};
static const char *const card_save_prompt[5] = {"SAVE GAME ? 1 BLOCK", "ENREGISTRER PARTIE ? BLOC 1", "rGUARDAR PARTIDA? 1 BLOCK", "SPIEL SPEICHERN? 1 BLOCK", "SALVI LA PARTITA? 1 BLOCCO"};
static const char *const card_saved[5] = {"GAME SAVED", "PARTIE ENREGISTREE", "PARTIDA GUARDADA", "SPIEL GESPEICHERT", "PARTITA SALVATA"};
static const char *const card_full[5] = {"MEMORY CARD IS FULL", "CARTE MEMOIRE SATUREE", "LA TARJETA DE MEMORIA ESTA LLENA", "SPEICHERKARTE IST VOLL", "LA MEMORY CARD q PIENA"};
static const char *const card_missing[5] = {"NO MEMORY CARD", "AUCUNE CARTE MEMOIRE", "NO HAY TARJETA DE MEMORIA", "KEINE SPEICHERKARTE VORHANDEN", "NESSUNA MEMORY CARD"};
static const char *const card_create_error[5] = {"COULD NOT CREATE BLOCK", "IMPOSSIBLE DE CRpER BLOC", "NO SE PUDO CREAR EL BLOCK", "BLOCK KONNTE NICHT ERSTELLT WERDEN", "IMPOSSIBILE CREARE IL BLOCCO"};
static const char *const card_save_error[5] = {"COULD NOT SAVE BLOCK", "IMPOSSIBLE D'ENREGISTRER BLOC", "NO SE PUDO GUARDAR EL BLOCK", "BLOCK KONNTE NICHT GESPEICHERT WERDEN", "IMPOSSIBILE SALVARE IL BLOCCO"};
static const char *const card_press[5] = {"PRESS", "APPUYER", "PRESIONAR", "DRuCKEN", "PREMI"};
static const char *const card_no_block[5] = {"NO GAME BLOCK", "AUCUN BLOC DE PARTIE", "NO HAY BLOCK DE PARTIDA", "KEIN SPIELEBLOCK", "NESSUN BLOCCO DEL GIOCO"};
static const char *const card_reading[5] = {"READING MEMORY CARD", "LECTURE CARTE MEMOIRE", "LEYENDO LA TARJETA DE MEMORIA", "SPEICHERKARTE WIRD GELESEN", "LETTURA MEMORY CARD"};
static const char *const card_wait[5] = {"PLEASE WAIT", "PATIENTEZ", "POR FAVOR, ESPERA", "BITTE WARTEN", "ATTENDERE PREGO"};
static const char *const card_saving[5] = {"SAVING 1 BLOCK", "SAUVEGARDE (1 BLOC) EN COURS", "GRABANDO 1 BLOQUE", "1 BLOCK WIRD GESPEICHERT", "STO SALVANDO 1 BLOCCO"};

static sint32 card_half(uint32 value)
{
    return (sint32)(value + (value >> 31)) >> 1;
}

static void card_style(uint32 style)
{
    if (card_dialog.race_font)
        race_font_set_color(style);
    else
        menu_font_set_color(style);
}

static uint32 card_width(uint32 font, const char *text)
{
    return card_dialog.race_font ? race_text_measure(5, text) : menu_text_measure(font & 255, text);
}

static void card_text(uint32 font, uint32 x, sint32 y, const char *text)
{
    if (card_dialog.race_font)
        race_text_draw(5, (sint32)x, y, text);
    else
        menu_text_draw(font & 255, (sint32)x, y, text);
}

static void card_center(const char *const table[5], sint32 y)
{
    uint32 width = card_width(0, table[game_settings.language]);
    uint32 x = card_half(card_dialog.width - width);
    card_text(0, x, y, table[game_settings.language]);
}

static uint32 card_confirm_pressed(void)
{
    FUNCTION_MARKER(0x800218CC, "SLUS_009.69");
    uint32 width = card_width(0, card_press[game_settings.language]);
    uint32 x;
    card_style(0);
    x = card_half(card_dialog.width - width);
    card_text(0, x, 212, card_press[game_settings.language]);
    if (card_dialog.race_font)
    {
        /* Original selects the resident style even before the route is reread */
        race_font_set_color(8);
        x = card_half(card_dialog.width - width) + width + 4;
        card_text(0, x, 212, "X");
    }
    else
    {
        POLY_FT4 *packet = &card_dialog.cross[frame_state.buffer_index];
        const TEXTURE_RECORD *descriptor = card_dialog.icon;
        x = card_half(card_dialog.width - width) + width;
        setXY4(packet, x + 6, 214, x + descriptor->w + 5, 214, x + 6, descriptor->h + 213, x + descriptor->w + 5, descriptor->h + 213);
        AddPrim(frame_state.current->ot, packet);
    }
    if (!(pad_inputs[0].pressed & 0x4000))
        return 0;
    pad_inputs[0].pressed = 0;
    return 1;
}

static uint32 card_choose_answer(uint32 font, uint32 initial_selection)
{
    FUNCTION_MARKER(0x80021B24, "SLUS_009.69");
    uint32 width, origin, selection;
    if (card_dialog.reset_choice)
    {
        card_dialog.choice = (uint8)initial_selection;
        card_dialog.reset_choice = 0;
    }
    card_style(0);
    if (!card_dialog.choice)
        card_style(1);
    width = card_width(font, card_yes[game_settings.language]);
    origin = card_half(card_dialog.width - width) - (uint32)card_half(width);
    card_text(font, origin - 4, 212, card_yes[game_settings.language]);
    card_style(0);
    if (card_dialog.choice == 1)
        card_style(1);
    card_text(font, origin + width + 4, 212, card_no[game_settings.language]);
    if (pad_inputs[0].pressed & 0x80)
    {
        if (card_dialog.choice)
            --card_dialog.choice;
        pad_inputs[0].pressed = 0;
    }
    if (pad_inputs[0].pressed & 0x20)
    {
        if (!card_dialog.choice)
            ++card_dialog.choice;
        pad_inputs[0].pressed = 0;
    }
    if (!(pad_inputs[0].pressed & 0x4000))
        return 0;
    selection = card_dialog.choice;
    card_dialog.reset_choice = 1;
    pad_inputs[0].pressed = 0;
    return selection + 1;
}

static uint32 card_poll_status(uint32 slot)
{
    FUNCTION_MARKER(0x80023B58, "SLUS_009.69");
    _card_info((sint32)(slot << 4));
    for (;;)
    {
        if (TestEvent((sint32)card_dialog.software_event[0]) == 1)
            return 0;
        if (TestEvent((sint32)card_dialog.software_event[1]) == 1)
            return 1;
        if (TestEvent((sint32)card_dialog.software_event[2]) == 1)
            return 2;
        if (TestEvent((sint32)card_dialog.software_event[3]) == 1)
            return 3;
    }
}

static uint32 card_create_file(uint32 slot)
{
    FUNCTION_MARKER(0x80023BD4, "SLUS_009.69");
    char path[32];
    sint32 descriptor;
    snprintf(path, sizeof(path), "bu%d0:BASLUS-00969", (sint32)slot);
    descriptor = openPSX(path, 0x10200);
    if (descriptor < 0)
        return 0;
    closePSX(descriptor);
    return 1;
}

static uint32 card_format_pending(uint32 channel)
{
    /* TODO: Bind original 8004D7B8 numeric-channel format to the toolset */
    XASSERT(!"unsupported memory card format");
    return 0;
}

uint32 card_dialog_update(void)
{
    FUNCTION_MARKER(0x80021DB8, "SLUS_009.69");
    uint32 state, value, counter;
    card_style(0);
    state = card_dialog.state;
    switch (state)
    {
        case 0:
            card_dialog.state = 1;
            break;
        case 1:
            card_dialog.state = 2;
            break;
        case 2:
        case 3:
            card_style(2);
            card_center(card_reading, 196);
            card_center(card_wait, 204);
            card_dialog.state = state + 1;
            if (state == 2)
                card_dialog.ready = 0;
            menu_session.show_results_background = 0;
            break;
        case 4:
            if (card_probe(card_dialog.slot))
            {
                card_dialog.ready = 1;
                card_dialog.state = 5;
            }
            else
            {
                card_dialog.ready = 0;
                if (card_probe(card_dialog.slot))
                {
                    card_dialog.state = 5;
                    card_dialog.ready = 1;
                }
                else
                {
                    card_dialog.state = 29;
                    card_dialog.ready = 0;
                }
            }
            if (card_dialog.save_after_format == 1)
                card_dialog.state = 13;
            value = card_poll_status(card_dialog.slot);
            card_dialog.previous_status = value;
            card_dialog.status = value;
            break;
        case 5:
            card_dialog.save_after_format = 0;
            break;
        case 6:
        case 13:
        case 20:
            card_center(state == 6 ? card_load_prompt : state == 13 ? card_save_prompt : card_overwrite, 196);
            value = card_choose_answer(0, 1);
            if (value == 1)
                card_dialog.state = state + 1;
            else if (value == 2)
                card_dialog.state = 5;
            break;
        case 7:
            card_dialog.state = card_save_count(card_dialog.slot) ? 8 : 34;
            break;
        case 8:
        case 9:
        case 15:
        case 16:
        case 23:
        case 24:
            card_style(2);
            card_center(state < 10 ? card_loading : state < 17 ? card_saving : card_formatting, state == 24 ? 164 : 196);
            card_center(card_wait, state == 24 ? 172 : 204);
            card_dialog.state = state + 1;
            menu_session.show_results_background = 0;
            break;
        case 10:
            card_dialog.state = save_load() == 1 ? 11 : 33;
            break;
        case 11:
            card_style(2);
            card_center(card_loaded, 196);
            if (card_confirm_pressed())
                card_dialog.state = 5;
            break;
        case 12:
            if (card_dialog.directory[card_dialog.slot].formatted)
            {
                if (card_save_count(card_dialog.slot))
                    card_dialog.state = 20;
                else if (card_is_full(card_dialog.slot) == 1)
                    card_dialog.state = 30;
                else
                    card_dialog.state = 13;
            }
            else
            {
                card_dialog.save_after_format = 1;
                card_dialog.state = 22;
            }
            break;
        case 14:
        case 21:
            card_dialog.state = 15;
            break;
        case 17:
            if (card_save_count(card_dialog.slot) || card_create_file(card_dialog.slot))
                card_dialog.state = save_write() == 1 ? 18 : 32;
            else
                card_dialog.state = 31;
            break;
        case 18:
            card_style(2);
            card_center(card_saved, 196);
            if (card_confirm_pressed())
                card_dialog.state = 19;
            break;
        case 19:
        case 28:
            card_dialog.state = 0;
            break;
        case 22:
            card_style(2);
            card_center(card_unformatted, 196);
            card_style(0);
            card_center(card_format_prompt, 204);
            value = card_choose_answer(0, 1);
            if (value == 1)
                card_dialog.state = 23;
            else if (value == 2)
                card_dialog.state = 5;
            break;
        case 25:
            card_dialog.state = card_format_pending(card_dialog.slot << 4) == 1 ? 26 : 35;
            break;
        case 26:
            card_dialog.state = 27;
            break;
        case 27:
            card_center(card_formatted, 196);
            if (card_confirm_pressed())
                card_dialog.state = 28;
            break;
        case 29:
            card_style(3);
            card_center(card_missing, 196);
            if (card_confirm_pressed())
                card_dialog.state = 5;
            break;
        case 30:
        case 31:
        case 32:
        case 33:
        case 34:
        case 35:
            card_style(3);
            card_center(state == 30 ? card_full : state == 31 ? card_create_error : state == 32 ? card_save_error : state == 33 ? card_load_error : state == 34 ? card_no_block : card_format_error, 196);
            if (card_confirm_pressed())
                card_dialog.state = 0;
            break;
        case 36:
            card_dialog.state = 0;
            return 1;
    }
    counter = card_dialog.ticks + 1;
    card_dialog.ticks = counter;
    if ((sint32)counter % 60 == 0)
    {
        value = card_poll_status(card_dialog.slot);
        card_dialog.status = value;
        if (value != card_dialog.previous_status)
        {
            card_dialog.previous_status = value;
            card_dialog.state = 0;
        }
    }
    return 0;
}
