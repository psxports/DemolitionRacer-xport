#ifndef DR_ONLINE_H
#define DR_ONLINE_H
#if USE_NET
sint32 online_selecting(void);
uint32 online_track(uint32 buttons);
void online_selection_step(void);
uint32 online_field_size(void);
sint32 online_driver(uint32 player);
void online_drive(void);
const char *online_pause_label(void);
sint32 online_finished(void);
void online_init(void);
void online_enter(void);
void online_browser(void);
void online_menu(void);
sint32 online_chat_draw(sint32 x);
sint32 online_chat_editing(void);
void online_transition(uint32 target);
sint32 online_transition_step(void);
void online_end(void);
sint32 online_quick(void);
sint32 online_active(void);
uint32 online_slot(void);
sint32 online_step(uint32 kind, uint32 scene);
uint8 *online_packet(uint32 player);
#else
    #define online_pause_label() ((const char *)0)
    #define online_finished() 0
    #define online_selecting() 0
    #define online_track(buttons) 0u
    #define online_selection_step() ((void)0)
    #define online_field_size() 16u
    #define online_driver(player) 0
    #define online_drive() ((void)0)
    #define online_init() ((void)0)
    #define online_enter() ((void)0)
    #define online_end() ((void)0)
    #define online_quick() 0
    #define online_active() 0
    #define online_slot() 0u
    #define online_step(kind, scene) 1
    #define online_packet(player) pad_packet_bytes[player]
#endif
#endif
