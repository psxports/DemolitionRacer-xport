#include <stdlib.h>
#include <string.h>

#include "game.h"
#include "psx_gpu.h"

static void menu_cursor_create(void);
static void menu_object_create(const MENU_OBJECT_DESC *object);
static void menu_cursor_update(void);
static void menu_animate_objects(void);

static const MENU_LABEL menu_label_defaults[LABEL_COUNT] = {
    {0},
    [LABEL_MAIN_TITLE] = {1, 0, {"MAIN MENU", "MENU PRINCIPAL", "MENx PRINCIPAL", "HAUPTMENu", "MENU PRINCIPALE"}},
    [LABEL_SINGLE_RACE] = {2, 2, {"SINGLE RACE", "COURSE UN JOUEUR", "CARRERA INDIVIDUAL", "EINZELRENNEN", "GARA SINGOLA"}},
    [LABEL_MULTIPLAYER] = {2, 2, {"MULTIPLAYER", "MULTIJOUEUR", "MULTIJUGADOR", "MEHRSPIELER", "MULTIGIOCATORE"}},
    [LABEL_NET_CHAT] = {0, 0, {"CHAT", "CHAT", "CHAT", "CHAT", "CHAT"}},
    [LABEL_ONLINE] = {2, 2, {"ONLINE", "ONLINE", "ONLINE", "ONLINE", "ONLINE"}},
    [LABEL_TWO_PLAYER] = {2, 2, {"SPLIT SCREEN", "ECRAN PARTAGE", "PANTALLA DIVIDIDA", "GETEILTER BILDSCHIRM", "SCHERMO DIVISO"}},
    [LABEL_LEAGUE] = {2, 2, {"DEMOLITION LEAGUE", "CHAMPIONNAT DEMOLITION", "CAMPEONATO DE DEMOLICIyN", "CHAOS-MEISTERSCHAFT", "LEGA DEMOLITION"}},
    [LABEL_OPTIONS] = {2, 2, {"OPTIONS", "OPTIONS", "OPCIONES", "OPTIONEN", "OPZIONI"}},
    [LABEL_SELECT] = {0, 0, {"SELECT", "SELECTIONNER", "SELECCIONAR", "WfHLEN", "SCEGLI"}},
    [LABEL_BACK] = {0, 0, {"BACK", "RETOUR", "REGRESAR", "ZURuCK", "INDIETRO"}},
    [LABEL_LOADING_SAVE] = {0, 0, {"LOADING SAVED GAME.", "CHARGEMENT D'UNE PARTIE", "CARGANDO PARTIDA", "GESPEICHERTES SPIEL WIRD GELADEN", "CARICAMENTO PARTITA"}},
    [LABEL_CARD_STATUS] = {0, 3, {"MEMORY CARD IN MEMORY CARD SLOT 1 IS FULL.", "LA CARTE MEMOIRE DANS FENTE POUR CARTE MEMOIRE 1 EST PLEINE", "LA TARJETA DE MEMORIA DENTRO DE LA RANURA DE TARJETA DE MEMORIA 1 ESTA LLENA", "MEMORY CARD IN SLOT 1 IST VOLL", "MEMORY CARD NELL'INGRESSO MEMORY CARD 1 PIENA"}},
    [LABEL_CARD_MISSING] = {0, 3, {"THERE IS NO MEMORY CARD IN MEMORY CARD SLOT 1.", "PAS DE CARTE MEMOIRE DANS LA FENTE POUR CARTE MEMOIRE Nl1", "NO HAY NINGUNA TARJETA DE MEMORIA DENTRO DE LA RANURA DE TARJETA DE MEMORIA 1", "KEINE MEMORY CARD IN SLOT 1", "NESSUNA MEMORY CARD NELL'INGRESSO MEMORY CARD 1"}},
    [LABEL_SAVE_UNAVAILABLE] = {0, 3, {"YOU WILL NOT BE ABLE TO SAVE.", "VOUS NE POURREZ PAS SAUVEGARDER", "NO PODRAS GRABAR", "SIE WERDEN NICHT SPEICHERN KoNNEN", "NON SARAI IN GRADO DI SALVARE"}},
    [LABEL_ENGLISH] = {2, 2, {"ENGLISH", "", "", "", ""}},
    [LABEL_FRENCH] = {2, 2, {"FRANCAIS", "", "", "", ""}},
    [LABEL_SPANISH] = {2, 2, {"ESPAdOL", "", "", "", ""}},
    [LABEL_GERMAN] = {2, 2, {"DEUTSCH", "", "", "", ""}},
    [LABEL_ITALIAN] = {2, 2, {"ITALIANO", "", "", "", ""}},
    [LABEL_OPTIONS_TITLE] = {1, 0, {"OPTIONS", "OPTIONS", "OPCIONES", "OPTIONEN", "OPZIONI"}},
    [LABEL_LOAD_SAVE] = {2, 2, {"LOAD/SAVE", "CHARGER/ENREGISTRER", "CARGAR/GUARDAR", "LADEN/SPEICHERN", "CARICA/SALVA"}},
    [LABEL_AUDIO] = {2, 2, {"AUDIO", "AUDIO", "AUDIO", "AUDIO", "AUDIO"}},
    [LABEL_SCREEN] = {2, 2, {"SCREEN CONFIGURATION", "CONFIGURATION ECRAN", "CONFIGURACIyN DE LA PANTALLA", "BILSCHIRMKONFIGURATION", "CONFIGURAZIONE SCHERMO"}},
    [LABEL_SETTINGS] = {2, 2, {"GAME SETTINGS", "PARAMETRES JEU", "CONFIGURACIyN DEL JUEGO", "SPIEL-EINSTELLUNGEN", "IMPOSTAZIONI DI GIOCO"}},
    [LABEL_CONTROLLER] = {2, 2, {"CONTROLLER CONFIGURATION", "CONFIGURATION CONTRwLEUR", "CONFIGURACIyN DE LOS MANDOS", "JOYSTICK-KONFIGURATION", "CONFIGURAZIONE CONTROLLER"}},
    [LABEL_HIGH_SCORES] = {2, 2, {"HIGH SCORES", "SCORES ELEVES", "MEJORES RESULTADOS", "HoCHST-PUNKTESTAND", "PUNTEGGI MIGLIORI"}},
    [LABEL_TRACK_TITLE] = {1, 0, {"TRACK SELECT -", "CHOIX DU CIRCUIT", "SELECCION DEL CIRCUITO", "WAHL DER SPUR", "SELEZIONE CIRCUITO"}},
    [LABEL_FORWARD] = {2, 2, {"FORWARD", "FAVANT", "ADELANTE", "VORWfRTS", "NORMALE"}},
    [LABEL_REVERSE] = {2, 2, {"REVERSE", "ARRIERE", "MARCHA ATRtS", "RuCKWfRTS", "INVERSO"}},
    [LABEL_LOCKED] = {2, 3, {"LOCKED", "VERROUILLE", "BLOQUEADO", "GESPERRT", "BLOCCATO"}},
    [LABEL_TRACK_NAME] = {1, 1, {"", "", "", "", ""}},
    [LABEL_CAR_TITLE] = {1, 0, {"CAR SELECT -", "SELECTIONNER VOITURE -", "SELECCIyN DEL COCHE -", "WAGEN WfHLEN -", "SCELTA VETTURA -"}},
    [LABEL_CAR_NAME] = {1, 1, {"", "", "", "", ""}},
    [LABEL_ACCELERATION] = {0, 0, {"ACCELERATION", "ACCELERATION", "ACELERACION", "BESCHLEUNIGUNG", "ACCELERAZIONE"}},
    [LABEL_SPEED] = {0, 0, {"TOP SPEED", "VITESSE MAX", "VELOCIDAD MAX.", "HoCHSTGESCHWINDIGKEIT", "VELOCITz DI PUNTA"}},
    [LABEL_HANDLING] = {0, 0, {"HANDLING", "CONTROLE", "DINAMICA", "HANDLING", "MANEGGEVOLEZZA"}},
    [LABEL_ARMOR] = {0, 0, {"ARMOR", "BLINDAGE", "BLINDAJE", "PANZER", "CORAZZA"}},
    [LABEL_RACE] = {0, 0, {"RACE", "COURSE", "CARRERA", "RENNEN", "GARA"}},
    [LABEL_PAINTSHOP] = {0, 0, {"PAINTSHOP", "ATELIER DE PEINTURE", "TALLER DE PINTURA", "LACKIERWERKSTATT", "VERNICIATURA"}},
    [LABEL_SCREEN_TITLE] = {1, 0, {"SCREEN CONFIGURATION", "CONFIGURATION ECRAN", "CONFIGURACIyN DE LA PANTALLA", "BILSCHIRMKONFIGURATION\t", "CONFIGURAZIONE SCHERMO"}},
    [LABEL_AUDIO_TITLE] = {1, 0, {"AUDIO SETTINGS", "PARAMETRES AUDIO", "CONFIGURACIyN DEL AUDIO", "AUDIO-EINSTELLUNGEN", "IMPOSTAZIONI AUDIO"}},
    [LABEL_SFX_VOLUME] = {2, 2, {"SFX VOLUME", "VOLUME EFFETS AUDIO", "VOLUMEN SFX", "LAUTSTfRKE SOUND-EFFEKTE", "VOLUME SFX"}},
    [LABEL_MUSIC_VOLUME] = {2, 2, {"MUSIC VOLUME", "VOLUME MUSIQUE", "VOLUMEN MxSICA", "LAUTSTfRKE MUSIK", "VOLUME MUSICA"}},
    [LABEL_CD_TRACK] = {2, 2, {"CD TRACK", "PISTE CD", "PISTA DE CD", "CD-SPUR", "TRACCIA CD"}},
    [LABEL_MODE_TITLE] = {1, 0, {"SELECT GAME -", "SELECTIONNER PARTIE", "SELECCIONAR PARTIDA", "SPIEL WfHLEN", "SELEZIONA PARTITA"}},
    [LABEL_MODE_NAME] = {1, 1, {"", "", "", "", ""}},
    [LABEL_SETTINGS_TITLE] = {1, 0, {"GAME SETTINGS", "PARAMETRES JEU", "CONFIGURACIyN DEL JUEGO", "SPIEL-EINSTELLUNGEN", "IMPOSTAZIONI DI GIOCO"}},
    [LABEL_POWER_UPS] = {2, 2, {"POWER UPS", "GAINS PUISSANCE :", "AUMENTO DE POTENCIA:", "POWER UPS:", "POTENZIAMENTI:"}},
    [LABEL_CHASE_LAPS] = {2, 2, {"CHASE LAPS", "TOUR DE POURSUITE", "VUELTAS DE PERSECUCION", "VERFOLGUNGSRUNDEN", "GIRI A INSEGUIMENTO"}},
    [LABEL_SPLIT_SCREEN] = {2, 2, {"SPLIT SCREEN", "FRACTIONNER ECRAN", "PANTALLA DIVIDIDA", "BILDSCHIRM TEILEN", "SCHERMO DIVISO"}},
    [LABEL_CREDITS] = {2, 2, {"VIEW CREDITS", "VOIR CREDITS", "VER CREDITOS", "CREDITS ANZEIGEN", "VISUALIZZA RICONOSCIMENTI"}},
    [LABEL_LAP_VALUE] = {2, 0, {"", "", "", "", ""}},
    [LABEL_POWER_VALUE] = {2, 0, {"", "", "", "", ""}},
    [LABEL_SPLIT_VALUE] = {2, 0, {"", "", "", "", ""}},
    [LABEL_PAINT_TITLE] = {1, 0, {"PAINTSHOP", "ATELIER DE PEINTURE", "TALLER DE PINTURA", "LACKIERWERKSTATT", "VERNICIATURA"}},
    [LABEL_PRIMARY] = {2, 2, {"COLOR 1", "COULEUR 1", "COLOR 1", "FARBE 1", "COLORE 1"}},
    [LABEL_SECONDARY] = {2, 2, {"COLOR 2", "COULEUR 2", "COLOR 2", "FARBE 2", "COLORE 2"}},
    [LABEL_RESET] = {2, 2, {"RESET", "REINITIALISER", "RESTABLECER", "ZURuCKSETZEN", "RESETTA"}},
    [LABEL_LOGO] = {2, 2, {"LOGO", "LOGO", "LOGO", "LOGO", "LOGO"}},
    [LABEL_FINISH] = {2, 2, {"FINISH", "TERMINER", "FINALIZAR", "FERTIGSTELLEN", "FINE"}},
    [LABEL_COLOR_HELP] = {0, 0, {"L1 SELECTS COLOR, R1 SELECTS BRIGHTNESS", "REGLEZ LA COULEUR AVEC LA TOUCHE L1", "BOTON R1 - SELECCION DEL COLOR", "MIT L1 STELLEN SIE DIE FARBE EIN", "L1 SELEZIONA IL COLORE"}},
    [LABEL_LOGO_HELP] = {0, 0, {"USE LEFT/RIGHT TO SELECT YOUR CAR LOGO", "FRENCH", "SPANISH", "GERMAN", "ITALIAN"}},
    [LABEL_CONTROLLER_TITLE] = {1, 0, {"CONTROLLER CONFIGURATION", "CONTRwLEUR CONFIGURATION", "MANDOS CONFIGURACIyN", "JOYSTICK\tKONFIGURATION", "CONTROLLER\tCONFIGURAZIONE"}},
    [LABEL_LEAGUE_TITLE] = {1, 0, {"DEMOLITION LEAGUE", "CHAMPIONNAT DEMOLITION", "CAMPEONATO DE DEMOLICIyN", "CHAOS-MEISTERSCHAFT", "LEGA DEMOLITION"}},
    [LABEL_LEAGUE_MENU] = {2, 2, {"LEAGUE MENU", "MENU CHAMPIONNAT", "MENU CAMPEONATO", "MEISTERSCHAFTSMENu", "MENU DEL CAMPIONATO"}},
    [LABEL_CONTINUE_LEAGUE] = {2, 2, {"CONTINUE LEAGUE IN PROGRESS", "REPRENDRE CHAMPIONNAT EN COURS", "SEGUIR EL CAMPEONATO CHE SE ESTA JUGANDO", "AKTUELLE MEISTERSCHAFT FORTSETZEN", "CONTINUA IL CAMPIONATO IN CORSO"}},
    [LABEL_LEAGUE_MENU_TITLE] = {1, 0, {"LEAGUE MENU", "FRENCH", "SPANISH", "GERMAN", "ITALIAN"}},
    [LABEL_ARENA] = {2, 2, {"ARENA LEAGUE", "CHAMPIONNAT CIRCUIT", "CAMPEONATO DE LA ARENA", "MEISTERSCHAFTSSTRECKE", "LEGA ARENA"}},
    [LABEL_ROOKIE] = {2, 2, {"ROOKIE LEAGUE", "CHAMPIONNAT DEBUTANTS", "CAMPEONATO AMATEUR", "MEISTERSCHAFT FuR ANFfNGER", "LEGA PRINCIPIANTI"}},
    [LABEL_SEMI_PRO] = {2, 2, {"SEMI PRO LEAGUE", "CHAMPIONNAT SEMI-PRO", "CAMPEONATO SEMIPROFESIONAL", "MEISTERSCHAFT FuR HALBPROFIS", "LEGA SEMI-PROLEGA"}},
    [LABEL_PRO] = {2, 2, {"PRO LEAGUE", "CHAMPIONNAT PRO", "CAMPEONATO PROFESIONAL", "PROFI-MEISTERSCHAFT", "LEGA PRO"}},
    [LABEL_ENDURANCE] = {2, 2, {"ENDURANCE LEAGUE", "CHAMPIONNAT ENDURANCE", "CAMPEONATO DE RESISTENCIA", "MEISTERSCHAFTSDAUER", "LEGA ENDURANCE"}},
    [LABEL_SINGLE_EVENT] = {1, 0, {"SINGLE EVENT", "FRENCH", "SPANISH", "GERMAN", "ITALIAN"}},
    [LABEL_CIRCUIT] = {2, 2, {"CIRCUIT", "CIRCUIT", "CIRCUITO", "STRECKE", "CIRCUITO"}},
    [LABEL_BOWL] = {2, 2, {"BOWL", "STADE", "CIRCUITO", "STADIUM", "STADIO"}},
    [LABEL_SPLIT_TITLE] = {1, 0, {"SELECT 2 PLAYER GAME", "SELECTIONNER MODE 2 JOUEURS", "SELECCIONAR PARTIDA DE 2 JUGADORES", "SPIEL FuR 2 SPIELER WfHLEN", "SCEGLI LA PARTITA DEL GIOCATORE 2"}},
    [LABEL_TEAM] = {2, 2, {"TEAM DEMOLITION", "DEMOLITION ECURIE", "DEMOLICIyN EN EQUIPO", "CHAOS-TEAM", "DEMOLITION A SQUADRE"}},
    [LABEL_HEAD_TO_HEAD] = {2, 2, {"HEAD 2 HEAD DEMOLITION", "DEMOLITION FACE A FACE", "DEMOLICIyN FRENTE A FRENTE", "FRONTAL-CRASH", "DEMOLITION TESTA A TESTA"}},
    [LABEL_CHASE] = {2, 2, {"CHASE", "POURSUITE", "PERSECUCIyN", "VERFOLGUNGSJAGD", "INSEGUIMENTO"}},
    [LABEL_SUICIDE] = {2, 2, {"SUICIDE", "SUICIDE", "SUICIDIO", "SELBSTMORD", "SUICIDIO"}},
    [LABEL_LAST_MAN] = {2, 2, {"LAST MAN STANDING", "DERNIER HOMME DANS LA COURSE", "xLTIMO JUGADOR RESTANTE", "SCHLUSSLICHT", "L'ULTIMO VINCE"}},
    [LABEL_CHICKEN] = {2, 2, {"CHICKEN", "POULE MOUILLEE", "GALLINA", "FEIGLING", "GALLINA"}},
    [LABEL_SPLIT_CAR_TITLE] = {1, 0, {"2 PLAYER CAR SELECT", "SELECTIONNER VOITURE JOUEUR 2", "SELECCIyN DEL COCHE DEL JUGADOR 2", "AUTO FuR SPIELER 2 WfHLEN", "SCELTA VETTURA GIOCATORE 2"}},
    [LABEL_NAME_1] = {1, 5, {"A", "A", "A", "A", "A"}},
    [LABEL_NAME_2] = {1, 5, {"A", "A", "A", "A", "A"}},
    [LABEL_NAME_3] = {1, 5, {"A", "A", "A", "A", "A"}},
    [LABEL_NAME_4] = {1, 5, {"A", "A", "A", "A", "A"}},
    [LABEL_NAME_5] = {1, 5, {"A", "A", "A", "A", "A"}},
    [LABEL_NAME_6] = {1, 5, {"A", "A", "A", "A", "A"}},
    [LABEL_NAME_7] = {1, 5, {"A", "A", "A", "A", "A"}},
    [LABEL_NAME_8] = {1, 5, {"A", "A", "A", "A", "A"}},
    [LABEL_NAME_TITLE] = {1, 0, {"ENTER YOUR NAME", "ENTRER NOM", "INTRODUCIR NOMBRE", "NAME EINGEBEN", "INSERISCI IL TUO NOME"}},
    [LABEL_KEY_A] = {2, 2, {"A", "A", "A", "A", "A"}},
    [LABEL_KEY_B] = {2, 2, {"B", "B", "B", "B", "B"}},
    [LABEL_KEY_C] = {2, 2, {"C", "C", "C", "C", "C"}},
    [LABEL_KEY_D] = {2, 2, {"D", "D", "D", "D", "D"}},
    [LABEL_KEY_E] = {2, 2, {"E", "E", "E", "E", "E"}},
    [LABEL_KEY_F] = {2, 2, {"F", "F", "F", "F", "F"}},
    [LABEL_KEY_G] = {2, 2, {"G", "G", "G", "G", "G"}},
    [LABEL_KEY_H] = {2, 2, {"H", "H", "H", "H", "H"}},
    [LABEL_KEY_I] = {2, 2, {"I", "I", "I", "I", "I"}},
    [LABEL_KEY_J] = {2, 2, {"J", "J", "J", "J", "J"}},
    [LABEL_KEY_K] = {2, 2, {"K", "K", "K", "K", "K"}},
    [LABEL_KEY_L] = {2, 2, {"L", "L", "L", "L", "L"}},
    [LABEL_KEY_M] = {2, 2, {"M", "M", "M", "M", "M"}},
    [LABEL_KEY_N] = {2, 2, {"N", "N", "N", "N", "N"}},
    [LABEL_KEY_O] = {2, 2, {"O", "O", "O", "O", "O"}},
    [LABEL_KEY_P] = {2, 2, {"P", "P", "P", "P", "P"}},
    [LABEL_KEY_Q] = {2, 2, {"Q", "Q", "Q", "Q", "Q"}},
    [LABEL_KEY_R] = {2, 2, {"R", "R", "R", "R", "R"}},
    [LABEL_KEY_S] = {2, 2, {"S", "S", "S", "S", "S"}},
    [LABEL_KEY_T] = {2, 2, {"T", "T", "T", "T", "T"}},
    [LABEL_KEY_U] = {2, 2, {"U", "U", "U", "U", "U"}},
    [LABEL_KEY_V] = {2, 2, {"V", "V", "V", "V", "V"}},
    [LABEL_KEY_W] = {2, 2, {"W", "W", "W", "W", "W"}},
    [LABEL_KEY_X] = {2, 2, {"X", "X", "X", "X", "X"}},
    [LABEL_KEY_Y] = {2, 2, {"Y", "Y", "Y", "Y", "Y"}},
    [LABEL_KEY_Z] = {2, 2, {"Z", "Z", "Z", "Z", "Z"}},
    [LABEL_KEY_SPACE] = {2, 2, {" ", " ", " ", " ", " "}},
    [LABEL_KEY_STAR] = {2, 2, {"*", "*", "*", "*", "*"}},
    [LABEL_KEY_BACKSPACE] = {2, 2, {"b", "b", "b", "b", "b"}},
    [LABEL_KEY_ACCEPT] = {2, 2, {"a", "a", "a", "a", "a"}},
    [LABEL_CARD_SLOT] = {1, 0, {"USE MEMORY CARD SLOT 1 ONLY", "FRENCH", "SPANISH", "GERMAN", "ITALIAN"}},
    [LABEL_SAVE] = {2, 2, {"SAVE", "ENREGISTRER", "GUARDAR", "SPEICHERN", "SALVA"}},
    [LABEL_LOAD] = {2, 2, {"LOAD", "CHARGER", "CARGAR", "LADEN", "CARICA"}},
    [LABEL_EXIT] = {2, 2, {"EXIT", "QUITTER", "SALIR", "BEENDEN", "ESCI"}},
    [LABEL_SCORES_TITLE] = {1, 0, {"HIGH SCORES -                  ", "SCORES ELEVES", "MEJORES RESULTADOS", "HoCHST-PUNKTESTAND", "PUNTEGGI MIGLIORI"}},
    [LABEL_SCORES_HELP] = {0, 0, {"PRESS LEFT/RIGHT TO SELECT TABLE", "APPUYEZ A GAUCHE OU A DROITE POUR SELECTIONNER LA TABLE", "PULSAR HACIA IZQUIERDA/DERECHA PARA SELECCIONAR EL CUADRO", "LINKS/RECHTS DRuCKEN, UM TABELLE ZU WfHLEN", "PREMI SINISTRA/DESTRA PER SELEZIONARE LA CLASSIFICA"}},
};

MENU_LABEL menu_labels[LABEL_COUNT];

void menu_labels_reset(void)
{
    memcpy(menu_labels, menu_label_defaults, sizeof(menu_labels));
}

typedef struct MENU_OPTION
{
    MENU_LABEL_ID control_id;
    MENU_LABEL_ID value_id;
    uint32 minimum;
    uint32 maximum;
    uint32 *value;
    const char *choices[6];
} MENU_OPTION;

static const MENU_OPTION menu_bindings[] = {
    {LABEL_CHASE_LAPS,   LABEL_LAP_VALUE,   1, 5, &game_settings.chase_laps,       {"0", "1", "2", "3", "4", "5"}},
    {LABEL_POWER_UPS,    LABEL_POWER_VALUE, 0, 1, &game_settings.powerups_enabled, {"OFF", "ON"}                 },
    {LABEL_SPLIT_SCREEN, LABEL_SPLIT_VALUE, 0, 1, &game_settings.split_vertical,   {"HORIZONTAL", "VERTICAL"}    },
};

static void menu_option_refresh(const MENU_OPTION *option)
{
    uint32 value = *option->value;
    XASSERT(value <= option->maximum);
    menu_labels[option->value_id].text[game_selection.language] = option->choices[value];
}

MENU_NAVIGATION menu_nav;
MENU_OBJECTS menu_objects;
MENU_OBJECT_PACKETS menu_object_packets;

static const MENU_OPTION *menu_options[3];
static uint32 menu_option_count;

typedef struct MENU_SCREEN
{
    void (*init)(void);
    void (*input)(MENU_LABEL_ID object);
    const MENU_OBJECT_DESC *objects;
    uint32 count;
} MENU_SCREEN;

const MENU_GRADIENT name_cell_active = {
    32,
    20,
    0,
    0,
    {{0, 160, 0}, {0, 160, 0}, {160, 160, 0}, {160, 160, 0}}
};
const MENU_GRADIENT name_cell_empty = {
    32,
    20,
    0,
    0,
    {{0, 0, 16}, {0, 0, 16}, {0, 0, 16}, {0, 0, 16}}
};
static const MENU_PREVIEW menu_preview = {
    1500,
    {{0, 12, 0}},
    {{0, 65536, 0}},
    {{3276, 2457, 0}},
    {32, 32, 32},
    {128, 128, 128}
};

static const MENU_CURVE menu_curves[] = {
    {{4096, 4096}, {4096, 0},    {4096, 512} },
    {{4096, 4096}, {4096, 0},    {4096, 512} },
    {{0, 0},       {4096, 4096}, {224, 4096} },
    {{4096, 4096}, {0, 0},       {4096, 224} },
    {{4096, 4096}, {4096, 4096}, {224, 4096} },
    {{4096, 0},    {4096, 4096}, {224, 4096} },
    {{4096, 4096}, {0, 4096},    {4096, 224} },
    {{4096, 4096}, {4096, 4096}, {4096, 4096}},
    {{0, 0},       {4096, 4096}, {256, 4096} },
};

static const MENU_CHILD menu_children_0[] = {
    {0, 0, {.label = LABEL_SELECT}, {472, 213}},
    {1, 0, {.sprite = "cross"}, {0x2000FFFD, 0x0000FFFD}},
    {8},
};

static const MENU_CHILD menu_children_1[] = {
    {1, 0, {.sprite = "Bar2"}, {0x00010000, 0x00020000}},
    {1, 0, {.sprite = "Bar1"}, {0x20000000, 0x80000000}},
    {3, 0, {.gradient = {496, 3, 0, 0, {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}}}}, {0x0000FF18, 0x40000000}},
    {8},
};

static const MENU_CHILD menu_children_2[] = {
    {1, 0, {.sprite = "Dbar1"}, {0, 0x00020000}},
    {1, 0, {.sprite = "Dbar2"}, {0x40000000, 0x80000000}},
    {3, 0, {.gradient = {494, 3, 0, 0, {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}}}}, {0, 0x40000000}},
    {3, 0, {.gradient = {6, 30, 0, 0, {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}}}}, {0x40000000, 0x20000002}},
    {8},
};

static const MENU_CHILD menu_children_3[] = {
    {0, 0, {.label = LABEL_BACK}, {320, 213}},
    {1, 0, {.sprite = "triangle"}, {0x2000FFFD, 0x0000FFFD}},
    {8},
};

static const MENU_CHILD menu_children_4[] = {
    {0, 0, {.label = LABEL_RACE}, {472, 213}},
    {1, 0, {.sprite = "cross"}, {0x2000FFFD, 0x0000FFFD}},
    {8},
};

static const MENU_CHILD menu_children_5[] = {
    {0, 0, {.label = LABEL_PAINTSHOP}, {320, 213}},
    {1, 0, {.sprite = "square"}, {0x2000FFFD, 0x0000FFFD}},
    {8},
};

static const MENU_CHILD menu_children_6[] = {
    {1, 1152, {.sprite = "led"}, {0, 0}},
    {1, 1024, {.sprite = "led"}, {0x40000009, 0x80000000}},
    {1, 1024, {.sprite = "led"}, {0x40000009, 0x80000000}},
    {1, 1024, {.sprite = "led"}, {0x40000009, 0x80000000}},
    {1, 1024, {.sprite = "led"}, {0x40000009, 0x80000000}},
    {1, 1024, {.sprite = "led"}, {0x40000009, 0x80000000}},
    {1, 1024, {.sprite = "led"}, {0x40000009, 0x80000000}},
    {1, 1024, {.sprite = "led"}, {0x40000009, 0x80000000}},
    {1, 1024, {.sprite = "led"}, {0x40000009, 0x80000000}},
    {1, 1024, {.sprite = "led"}, {0x40000009, 0x80000000}},
    {1, 1024, {.sprite = "led"}, {0x40000009, 0x80000000}},
    {1, 1024, {.sprite = "led"}, {0x40000009, 0x80000000}},
    {1, 2048, {.sprite = "led"}, {0x40000009, 0x80000000}},
    {1, 2048, {.sprite = "led"}, {0x40000009, 0x80000000}},
    {1, 2048, {.sprite = "led"}, {0x40000009, 0x80000000}},
    {1, 2048, {.sprite = "led"}, {0x40000009, 0x80000000}},
    {3, 0, {.gradient = {191, 15, 0, 0, {{0, 0, 32}, {0, 0, 32}, {0, 0, 16}, {0, 0, 0}}}}, {2, 0x0000FFFF}},
    {8},
};

static const MENU_CHILD menu_children_7[] = {
    {1, 1280, {.sprite = "led"}, {0, 0}},
    {1, 1024, {.sprite = "led"}, {0x40000009, 0x80000000}},
    {1, 1024, {.sprite = "led"}, {0x40000009, 0x80000000}},
    {1, 1024, {.sprite = "led"}, {0x40000009, 0x80000000}},
    {1, 1024, {.sprite = "led"}, {0x40000009, 0x80000000}},
    {1, 1024, {.sprite = "led"}, {0x40000009, 0x80000000}},
    {1, 1024, {.sprite = "led"}, {0x40000009, 0x80000000}},
    {1, 1024, {.sprite = "led"}, {0x40000009, 0x80000000}},
    {1, 1024, {.sprite = "led"}, {0x40000009, 0x80000000}},
    {1, 1024, {.sprite = "led"}, {0x40000009, 0x80000000}},
    {1, 1024, {.sprite = "led"}, {0x40000009, 0x80000000}},
    {1, 1024, {.sprite = "led"}, {0x40000009, 0x80000000}},
    {1, 2048, {.sprite = "led"}, {0x40000009, 0x80000000}},
    {1, 2048, {.sprite = "led"}, {0x40000009, 0x80000000}},
    {1, 2048, {.sprite = "led"}, {0x40000009, 0x80000000}},
    {1, 2048, {.sprite = "led"}, {0x40000009, 0x80000000}},
    {3, 0, {.gradient = {191, 15, 0, 0, {{0, 0, 32}, {0, 0, 32}, {0, 0, 16}, {0, 0, 0}}}}, {2, 0x0000FFFF}},
    {8},
};

static const MENU_CHILD menu_children_8[] = {
    {1, 32, {.sprite = "Chick"}, {0x000200FF, 0x00020078}},
    {3, 32, {.gradient = {240, 66, 4294967196, 0, {{8, 16, 8}, {10, 16, 8}, {0, 0, 0}, {0, 0, 0}}}}, {4, 2}},
    {8},
};

static const MENU_CHILD menu_children_9[] = {
    {1, 32, {.sprite = "Chase"}, {0x000202FF, 0x00020078}},
    {3, 32, {.gradient = {240, 66, 4294967196, 0, {{8, 16, 8}, {10, 16, 8}, {0, 0, 0}, {0, 0, 0}}}}, {4, 2}},
    {8},
};

static const MENU_CHILD menu_children_10[] = {
    {0, 256, {.label = LABEL_NAME_1}, {0, 0}},
    {0, 0, {.label = LABEL_NAME_2}, {0x80000021, 0}},
    {0, 0, {.label = LABEL_NAME_3}, {0x80000021, 0}},
    {0, 0, {.label = LABEL_NAME_4}, {0x80000021, 0}},
    {0, 0, {.label = LABEL_NAME_5}, {0x80000021, 0}},
    {0, 0, {.label = LABEL_NAME_6}, {0x80000021, 0}},
    {0, 0, {.label = LABEL_NAME_7}, {0x80000021, 0}},
    {0, 0, {.label = LABEL_NAME_8}, {0x80000021, 0}},
    {8},
};

static const MENU_CHILD menu_children_11[] = {
    {3, 128, {.gradient = {32, 20, 0, 0, {{0, 160, 0}, {0, 160, 0}, {160, 160, 0}, {160, 160, 0}}}}, {0, 0}},
    {3, 0, {.gradient = {32, 20, 0, 0, {{0, 0, 16}, {0, 0, 16}, {0, 0, 16}, {0, 0, 16}}}}, {0x40000002, 0}},
    {3, 0, {.gradient = {32, 20, 0, 0, {{0, 0, 16}, {0, 0, 16}, {0, 0, 16}, {0, 0, 16}}}}, {0x40000002, 0}},
    {3, 0, {.gradient = {32, 20, 0, 0, {{0, 0, 16}, {0, 0, 16}, {0, 0, 16}, {0, 0, 16}}}}, {0x40000002, 0}},
    {3, 0, {.gradient = {32, 20, 0, 0, {{0, 0, 16}, {0, 0, 16}, {0, 0, 16}, {0, 0, 16}}}}, {0x40000002, 0}},
    {3, 0, {.gradient = {32, 20, 0, 0, {{0, 0, 16}, {0, 0, 16}, {0, 0, 16}, {0, 0, 16}}}}, {0x40000002, 0}},
    {3, 0, {.gradient = {32, 20, 0, 0, {{0, 0, 16}, {0, 0, 16}, {0, 0, 16}, {0, 0, 16}}}}, {0x40000002, 0}},
    {3, 0, {.gradient = {32, 20, 0, 0, {{0, 0, 16}, {0, 0, 16}, {0, 0, 16}, {0, 0, 16}}}}, {0x40000002, 0}},
    {8},
};

static const MENU_OBJECT_DESC menu_screen_0[] = {
    {0, 0,   {.label = LABEL_MAIN_TITLE},       {0, 0}, {40, 0x0002001B},         {40, 0x0002012C},         {40, 0x0002012C},         {&menu_curves[3], &menu_curves[3]}, NULL           },
    {0, 144, {.label = LABEL_LOADING_SAVE},     {0, 0}, {0x00020100, 0x000200D5}, {0, 0},                   {0, 0},                   {&menu_curves[7], &menu_curves[7]}, NULL           },
    {0, 16,  {.label = LABEL_CARD_MISSING},     {0, 0}, {0x00020100, 0x000200CB}, {0, 0},                   {0, 0},                   {&menu_curves[7], &menu_curves[7]}, NULL           },
    {0, 16,  {.label = LABEL_CARD_STATUS},      {0, 0}, {0x00020100, 0x000200CB}, {0, 0},                   {0, 0},                   {&menu_curves[7], &menu_curves[7]}, NULL           },
    {0, 16,  {.label = LABEL_SAVE_UNAVAILABLE}, {0, 0}, {0x00020100, 0x000200D5}, {0, 0},                   {0, 0},                   {&menu_curves[7], &menu_curves[7]}, NULL           },
    {4, 0,   {0},                               {0, 0}, {0x000101E8, 0x000200D5}, {0x000101A4, 0x0002FED4}, {0x000101A4, 0x0002FED4}, {&menu_curves[3], &menu_curves[3]}, menu_children_0},
    {4, 0,   {0},                               {0, 0}, {0x000101FF, 0x0002001B}, {0x00010400, 0x0002001B}, {0x00010400, 0x0002001B}, {&menu_curves[4], &menu_curves[4]}, menu_children_1},
    {4, 0,   {0},                               {0, 0}, {0, 0x000200D5},          {0x0000FC00, 0x000200D5}, {0x0000FC00, 0x000200D5}, {&menu_curves[4], &menu_curves[4]}, menu_children_2},
    {0, 4,   {.label = LABEL_SINGLE_RACE},      {0, 0}, {0x00020100, 77},         {0x00020400, 77},         {0x00020100, 0x0000FF80}, {&menu_curves[5], &menu_curves[6]}, NULL           },
    {0, 4,   {.label = LABEL_LEAGUE},           {5, 5}, {0x00020100, 101},        {0x0002FC00, 101},        {0x00020100, 368},        {&menu_curves[5], &menu_curves[6]}, NULL           },
    {0, 4,   {.label = LABEL_MULTIPLAYER},      {0, 0}, {0x00020100, 125},        {0x0002FC00, 125},        {0x00020100, 368},        {&menu_curves[5], &menu_curves[6]}, NULL           },
    {0, 4,   {.label = LABEL_OPTIONS},          {0, 0}, {0x00020100, 149},        {0x0002FC00, 149},        {0x00020100, 368},        {&menu_curves[5], &menu_curves[6]}, NULL           },
};

static const MENU_OBJECT_DESC menu_screen_1[] = {
    {4, 0, {0},                      {0, 0}, {0x000101FF, 0x0002001B}, {0x00010400, 0x0002001B}, {0x00010400, 0x0002001B}, {&menu_curves[4], &menu_curves[4]}, menu_children_1},
    {4, 0, {0},                      {0, 0}, {0, 0x000200D5},          {0x0000FC00, 0x000200D5}, {0x0000FC00, 0x000200D5}, {&menu_curves[4], &menu_curves[4]}, menu_children_2},
    {0, 4, {.label = LABEL_ENGLISH}, {5, 5}, {0x00020100, 65},         {0x00020400, 65},         {0x00020100, 0x0000FF80}, {&menu_curves[5], &menu_curves[6]}, NULL           },
    {0, 4, {.label = LABEL_FRENCH},  {5, 5}, {0x00020100, 89},         {0x00020400, 89},         {0x00020100, 0x0000FF80}, {&menu_curves[5], &menu_curves[6]}, NULL           },
    {0, 4, {.label = LABEL_SPANISH}, {5, 5}, {0x00020100, 113},        {0x00020400, 113},        {0x00020100, 0x0000FF80}, {&menu_curves[5], &menu_curves[6]}, NULL           },
    {0, 4, {.label = LABEL_GERMAN},  {5, 5}, {0x00020100, 137},        {0x00020400, 137},        {0x00020100, 0x0000FF80}, {&menu_curves[5], &menu_curves[6]}, NULL           },
    {0, 4, {.label = LABEL_ITALIAN}, {5, 5}, {0x00020100, 161},        {0x00020400, 161},        {0x00020100, 0x0000FF80}, {&menu_curves[5], &menu_curves[6]}, NULL           },
};

static const MENU_OBJECT_DESC menu_screen_2[] = {
    {0, 0, {.label = LABEL_OPTIONS_TITLE}, {0, 0},   {40, 0x0002001B},         {40, 0x0002012C},         {40, 0x0002012C},         {&menu_curves[3], &menu_curves[3]}, NULL           },
    {4, 0, {0},                            {0, 0},   {0x000101E8, 0x000200CE}, {0x000101A4, 0x0002FED4}, {0x000101A4, 0x0002FED4}, {&menu_curves[3], &menu_curves[3]}, menu_children_0},
    {4, 0, {0},                            {0, 0},   {0x000101E8, 0x000200DC}, {0x000101A4, 0x0002FED4}, {0x000101A4, 0x0002FED4}, {&menu_curves[3], &menu_curves[3]}, menu_children_3},
    {4, 0, {0},                            {0, 0},   {0x000101FF, 0x0002001B}, {0x00010400, 0x0002001B}, {0x00010400, 0x0002001B}, {&menu_curves[4], &menu_curves[4]}, menu_children_1},
    {4, 0, {0},                            {0, 0},   {0, 0x000200D5},          {0x0000FC00, 0x000200D5}, {0x0000FC00, 0x000200D5}, {&menu_curves[4], &menu_curves[4]}, menu_children_2},
    {0, 4, {.label = LABEL_LOAD_SAVE},     {0, 0},   {0x00020100, 53},         {0x00020400, 53},         {0x00020100, 0x0000FF80}, {&menu_curves[5], &menu_curves[6]}, NULL           },
    {0, 4, {.label = LABEL_AUDIO},         {0, 0},   {0x00020100, 77},         {0x0002FC00, 77},         {0x00020100, 0x0000FF80}, {&menu_curves[5], &menu_curves[6]}, NULL           },
    {0, 4, {.label = LABEL_SCREEN},        {5, 5},   {0x00020100, 101},        {0x00020400, 101},        {0x00020100, 0x0000FF80}, {&menu_curves[5], &menu_curves[6]}, NULL           },
    {0, 4, {.label = LABEL_SETTINGS},      {5, 5},   {0x00020100, 125},        {0x0002FC00, 125},        {0x00020100, 368},        {&menu_curves[5], &menu_curves[6]}, NULL           },
    {0, 4, {.label = LABEL_CONTROLLER},    {10, 10}, {0x00020100, 149},        {0x00020400, 149},        {0x00020100, 368},        {&menu_curves[5], &menu_curves[6]}, NULL           },
    {0, 4, {.label = LABEL_HIGH_SCORES},   {10, 10}, {0x00020100, 173},        {0x0002FC00, 173},        {0x00020100, 368},        {&menu_curves[5], &menu_curves[6]}, NULL           },
};

static const MENU_OBJECT_DESC menu_screen_3[] = {
    {7, 8224, {0},                          {0, 0}, {0x00020100, 0x00020078}, {0, 0},                   {0x000100FF, 512},        {&menu_curves[7], &menu_curves[7]}, NULL           },
    {4, 0,    {0},                          {0, 0}, {0x000101E8, 0x000200CE}, {0x000101A4, 0x0002FED4}, {0x000101A4, 0x0002FED4}, {&menu_curves[3], &menu_curves[3]}, menu_children_0},
    {4, 0,    {0},                          {0, 0}, {0x000101E8, 0x000200DC}, {0x000101A4, 0x0002FED4}, {0x000101A4, 0x0002FED4}, {&menu_curves[3], &menu_curves[3]}, menu_children_3},
    {0, 0,    {.label = LABEL_TRACK_TITLE}, {0, 0}, {40, 0x0002001B},         {40, 0x0002012C},         {40, 0x0002012C},         {&menu_curves[3], &menu_curves[3]}, NULL           },
    {0, 0,    {.label = LABEL_TRACK_NAME},  {0, 0}, {248, 0x0002001B},        {232, 0x0002012C},        {232, 0x0002012C},        {&menu_curves[3], &menu_curves[3]}, NULL           },
    {4, 0,    {0},                          {0, 0}, {0x000101FF, 0x0002001B}, {0x00010400, 0x0002001B}, {0x00010400, 0x0002001B}, {&menu_curves[4], &menu_curves[4]}, menu_children_1},
    {4, 0,    {0},                          {0, 0}, {0, 0x000200D5},          {0x0000FC00, 0x000200D5}, {0x0000FC00, 0x000200D5}, {&menu_curves[4], &menu_curves[4]}, menu_children_2},
    {0, 272,  {.label = LABEL_LOCKED},      {0, 0}, {0x00020100, 0x00020078}, {0, 0},                   {0, 0},                   {&menu_curves[7], &menu_curves[7]}, NULL           },
    {1, 145,  {.sprite = "Arrow"},          {0, 0}, {0, 0x00020078},          {0x0002FFC0, 0x00020078}, {0x0002FFC0, 0x00020078}, {&menu_curves[2], &menu_curves[2]}, NULL           },
    {1, 8,    {.sprite = "Arrow"},          {0, 0}, {0x000101FF, 0x00020078}, {0x00020240, 0x00020078}, {0x00020240, 0x00020078}, {&menu_curves[2], &menu_curves[2]}, NULL           },
    {0, 20,   {.label = LABEL_FORWARD},     {0, 0}, {0x00020100, 101},        {0, 0},                   {0x000100FF, 512},        {&menu_curves[7], &menu_curves[7]}, NULL           },
    {0, 20,   {.label = LABEL_REVERSE},     {0, 0}, {0x00020100, 125},        {0, 0},                   {0x000100FF, 512},        {&menu_curves[7], &menu_curves[7]}, NULL           },
};

static const MENU_OBJECT_DESC menu_screen_4[] = {
    {0, 0,   {.label = LABEL_CAR_TITLE},    {0, 0}, {40, 0x0002001B},         {40, 0x0002012C},         {40, 0x0002012C},         {&menu_curves[3], &menu_curves[3]}, NULL           },
    {4, 0,   {0},                           {0, 0}, {0x000101E8, 0x000200CE}, {0x000101A4, 0x0002FED4}, {0x000101A4, 0x0002FED4}, {&menu_curves[3], &menu_curves[3]}, menu_children_4},
    {4, 0,   {0},                           {0, 0}, {0x000101E8, 0x000200DC}, {0x000101A4, 0x0002FED4}, {0x000101A4, 0x0002FED4}, {&menu_curves[3], &menu_curves[3]}, menu_children_3},
    {4, 0,   {0},                           {0, 0}, {0x00010190, 0x000200CE}, {0x000101A4, 0x0002FED4}, {0x000101A4, 0x0002FED4}, {&menu_curves[3], &menu_curves[3]}, menu_children_5},
    {0, 0,   {.label = LABEL_ACCELERATION}, {0, 0}, {32, 150},                {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[3], &menu_curves[3]}, NULL           },
    {0, 0,   {.label = LABEL_SPEED},        {0, 0}, {32, 162},                {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[3], &menu_curves[3]}, NULL           },
    {0, 0,   {.label = LABEL_HANDLING},     {0, 0}, {32, 174},                {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[3], &menu_curves[3]}, NULL           },
    {0, 0,   {.label = LABEL_ARMOR},        {0, 0}, {32, 186},                {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[3], &menu_curves[3]}, NULL           },
    {0, 0,   {.label = LABEL_CAR_NAME},     {0, 0}, {204, 0x0002001B},        {204, 0x0002012C},        {204, 0x0002012C},        {&menu_curves[3], &menu_curves[3]}, NULL           },
    {4, 0,   {0},                           {0, 0}, {0x000101FF, 0x0002001B}, {0x00010400, 0x0002001B}, {0x00010400, 0x0002001B}, {&menu_curves[4], &menu_curves[4]}, menu_children_1},
    {4, 0,   {0},                           {0, 0}, {0, 0x000200D5},          {0x0000FC00, 0x000200D5}, {0x0000FC00, 0x000200D5}, {&menu_curves[4], &menu_curves[4]}, menu_children_2},
    {0, 272, {.label = LABEL_LOCKED},       {0, 0}, {0x00020100, 0x00020078}, {0, 0},                   {0x000100FF, 512},        {&menu_curves[7], &menu_curves[7]}, NULL           },
    {1, 145, {.sprite = "Arrow"},           {0, 0}, {0, 0x00020078},          {0x0002FFC0, 0x00020078}, {0x0002FFC0, 0x00020078}, {&menu_curves[2], &menu_curves[2]}, NULL           },
    {1, 8,   {.sprite = "Arrow"},           {0, 0}, {0x000101FF, 0x00020078}, {0x00020240, 0x00020078}, {0x00020240, 0x00020078}, {&menu_curves[2], &menu_curves[2]}, NULL           },
    {2, 32,  {.preview = &menu_preview},    {0, 0}, {0, 0},                   {0, 0},                   {0x000100FF, 512},        {&menu_curves[7], &menu_curves[7]}, NULL           },
};

static const MENU_OBJECT_DESC menu_screen_5[] = {
    {0, 0,   {.label = LABEL_SCREEN_TITLE}, {0, 0}, {40, 0x0002001B},         {40, 0x0002012C},         {40, 0x0002012C},         {&menu_curves[3], &menu_curves[3]}, NULL           },
    {4, 0,   {0},                           {0, 0}, {0x000101E8, 0x000200D5}, {0x000101A4, 0x0002FED4}, {0x000101A4, 0x0002FED4}, {&menu_curves[3], &menu_curves[3]}, menu_children_3},
    {4, 0,   {0},                           {0, 0}, {0x000101FF, 0x0002001B}, {0x00010400, 0x0002001B}, {0x00010400, 0x0002001B}, {&menu_curves[4], &menu_curves[4]}, menu_children_1},
    {4, 0,   {0},                           {0, 0}, {0, 0x000200D5},          {0x0000FC00, 0x000200D5}, {0x0000FC00, 0x000200D5}, {&menu_curves[4], &menu_curves[4]}, menu_children_2},
    {1, 160, {.sprite = "Arrow"},           {0, 0}, {304, 0x00020078},        {0x0000FC00, 0x000200D5}, {0x0000FC00, 0x000200D5}, {&menu_curves[4], &menu_curves[4]}, NULL           },
    {1, 33,  {.sprite = "Arrow"},           {0, 0}, {0x000100CF, 0x00020078}, {0x0000FC00, 0x000200D5}, {0x0000FC00, 0x000200D5}, {&menu_curves[4], &menu_curves[4]}, NULL           },
    {1, 32,  {.sprite = "ArrowU"},          {0, 0}, {0x000200FF, 0x00010058}, {0x0000FC00, 0x000200D5}, {0x0000FC00, 0x000200D5}, {&menu_curves[4], &menu_curves[4]}, NULL           },
    {1, 34,  {.sprite = "ArrowU"},          {0, 0}, {0x000200FF, 152},        {0x0000FC00, 0x000200D5}, {0x0000FC00, 0x000200D5}, {&menu_curves[4], &menu_curves[4]}, NULL           },
};

static const MENU_OBJECT_DESC menu_screen_6[] = {
    {0, 0, {.label = LABEL_AUDIO_TITLE},  {0, 0}, {40, 0x0002001B},         {40, 0x0002012C},         {40, 0x0002012C},         {&menu_curves[3], &menu_curves[3]}, NULL           },
    {4, 0, {0},                           {0, 0}, {0x000101E8, 0x000200D5}, {0x000101A4, 0x0002FED4}, {0x000101A4, 0x0002FED4}, {&menu_curves[3], &menu_curves[3]}, menu_children_3},
    {4, 0, {0},                           {0, 0}, {0x000101FF, 0x0002001B}, {0x00010400, 0x0002001B}, {0x00010400, 0x0002001B}, {&menu_curves[4], &menu_curves[4]}, menu_children_1},
    {4, 0, {0},                           {0, 0}, {0, 0x000200D5},          {0x0000FC00, 0x000200D5}, {0x0000FC00, 0x000200D5}, {&menu_curves[4], &menu_curves[4]}, menu_children_2},
    {0, 4, {.label = LABEL_SFX_VOLUME},   {0, 0}, {0x000100E8, 89},         {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[7], &menu_curves[7]}, NULL           },
    {1, 0, {.sprite = "led1"},            {0, 0}, {264, 91},                {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[5], &menu_curves[7]}, NULL           },
    {4, 0, {0},                           {0, 0}, {269, 95},                {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[7], &menu_curves[7]}, menu_children_6},
    {0, 4, {.label = LABEL_MUSIC_VOLUME}, {0, 0}, {0x000100E8, 113},        {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[7], &menu_curves[7]}, NULL           },
    {1, 0, {.sprite = "led1"},            {0, 0}, {264, 115},               {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[7], &menu_curves[7]}, NULL           },
    {4, 0, {0},                           {0, 0}, {269, 119},               {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[7], &menu_curves[7]}, menu_children_7},
    {0, 4, {.label = LABEL_CD_TRACK},     {0, 0}, {0x000100E8, 137},        {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[7], &menu_curves[7]}, NULL           },
};

static const MENU_OBJECT_DESC menu_screen_7[] = {
    {0, 0,   {.label = LABEL_MODE_TITLE}, {0, 0}, {40, 0x0002001B},         {40, 0x0002012C},         {40, 0x0002012C},         {&menu_curves[3], &menu_curves[3]}, NULL           },
    {4, 0,   {0},                         {0, 0}, {0x000101E8, 0x000200CE}, {0x000101A4, 0x0002FED4}, {0x000101A4, 0x0002FED4}, {&menu_curves[3], &menu_curves[3]}, menu_children_0},
    {4, 0,   {0},                         {0, 0}, {0x000101E8, 0x000200DC}, {0x000101A4, 0x0002FED4}, {0x000101A4, 0x0002FED4}, {&menu_curves[3], &menu_curves[3]}, menu_children_3},
    {0, 0,   {.label = LABEL_MODE_NAME},  {0, 0}, {220, 0x0002001B},        {232, 0x0002012C},        {232, 0x0002012C},        {&menu_curves[3], &menu_curves[3]}, NULL           },
    {4, 0,   {0},                         {0, 0}, {0x000101FF, 0x0002001B}, {0x00010400, 0x0002001B}, {0x00010400, 0x0002001B}, {&menu_curves[4], &menu_curves[4]}, menu_children_1},
    {4, 0,   {0},                         {0, 0}, {0, 0x000200D5},          {0x0000FC00, 0x000200D5}, {0x0000FC00, 0x000200D5}, {&menu_curves[4], &menu_curves[4]}, menu_children_2},
    {0, 272, {.label = LABEL_LOCKED},     {0, 0}, {0x00020100, 0x00020078}, {0, 0},                   {0, 0},                   {&menu_curves[7], &menu_curves[7]}, NULL           },
    {1, 145, {.sprite = "Arrow"},         {0, 0}, {0, 0x00020078},          {0x0002FFC0, 0x00020078}, {0x0002FFC0, 0x00020078}, {&menu_curves[2], &menu_curves[2]}, NULL           },
    {1, 8,   {.sprite = "Arrow"},         {0, 0}, {0x000101FF, 0x00020078}, {0x00020240, 0x00020078}, {0x00020240, 0x00020078}, {&menu_curves[2], &menu_curves[2]}, NULL           },
    {4, 0,   {0},                         {0, 0}, {0x000200FF, 0x00020078}, {0x000100FF, 512},        {0x000100FF, 512},        {&menu_curves[8], &menu_curves[7]}, menu_children_8},
    {4, 0,   {0},                         {0, 0}, {0x000202FF, 0x00020078}, {0x000100FF, 512},        {0x000100FF, 512},        {&menu_curves[8], &menu_curves[7]}, menu_children_9},
};

static const MENU_OBJECT_DESC menu_screen_8[] = {
    {0, 0,  {.label = LABEL_SETTINGS_TITLE}, {0, 0}, {40, 0x0002001B},         {40, 0x0002012C},         {40, 0x0002012C},         {&menu_curves[3], &menu_curves[3]}, NULL           },
    {4, 0,  {0},                             {0, 0}, {0x000101E8, 0x000200D5}, {0x000101A4, 0x0002FED4}, {0x000101A4, 0x0002FED4}, {&menu_curves[3], &menu_curves[3]}, menu_children_3},
    {4, 0,  {0},                             {0, 0}, {0x000101FF, 0x0002001B}, {0x00010400, 0x0002001B}, {0x00010400, 0x0002001B}, {&menu_curves[4], &menu_curves[4]}, menu_children_1},
    {4, 0,  {0},                             {0, 0}, {0, 0x000200D5},          {0x0000FC00, 0x000200D5}, {0x0000FC00, 0x000200D5}, {&menu_curves[4], &menu_curves[4]}, menu_children_2},
    {0, 36, {.label = LABEL_POWER_UPS},      {0, 0}, {0x000100E8, 77},         {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[7], &menu_curves[7]}, NULL           },
    {0, 36, {.label = LABEL_CHASE_LAPS},     {0, 0}, {0x000100E8, 101},        {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[7], &menu_curves[7]}, NULL           },
    {0, 36, {.label = LABEL_SPLIT_SCREEN},   {0, 0}, {0x000100E8, 125},        {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[7], &menu_curves[7]}, NULL           },
    {0, 4,  {.label = LABEL_CREDITS},        {0, 0}, {0x000100E8, 149},        {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[7], &menu_curves[7]}, NULL           },
    {0, 32, {.label = LABEL_POWER_VALUE},    {0, 0}, {264, 77},                {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[7], &menu_curves[7]}, NULL           },
    {0, 32, {.label = LABEL_LAP_VALUE},      {0, 0}, {264, 101},               {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[7], &menu_curves[7]}, NULL           },
    {0, 32, {.label = LABEL_SPLIT_VALUE},    {0, 0}, {264, 125},               {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[7], &menu_curves[7]}, NULL           },
};

static const MENU_OBJECT_DESC menu_screen_9[] = {
    {0, 0,    {.label = LABEL_PAINT_TITLE},                                                       {0, 0}, {40, 0x0002001B},         {40, 0x0002012C},         {40, 0x0002012C},         {&menu_curves[3], &menu_curves[3]}, NULL           },
    {4, 0,    {0},                                                                                {0, 0}, {0x000101E8, 0x000200D5}, {0x000101A4, 0x0002FED4}, {0x000101A4, 0x0002FED4}, {&menu_curves[3], &menu_curves[3]}, menu_children_0},
    {1, 19,   {.sprite = "TMPLOGO"},                                                              {0, 0}, {0x00020100, 0x00020078}, {0, 0},                   {0, 0},                   {&menu_curves[2], &menu_curves[2]}, NULL           },
    {3, 19,   {.gradient = {64, 64, 0, 0, {{0, 0, 16}, {0, 0, 16}, {0, 0, 16}, {0, 0, 16}}}},     {0, 0}, {0x00020100, 0x00020078}, {0, 0},                   {0, 0},                   {&menu_curves[2], &menu_curves[2]}, NULL           },
    {0, 16,   {.label = LABEL_LOGO_HELP},                                                         {0, 0}, {64, 0x000200D5},         {0x000101A4, 0x0002FED4}, {0x000101A4, 0x0002FED4}, {&menu_curves[3], &menu_curves[3]}, NULL           },
    {0, 16,   {.label = LABEL_COLOR_HELP},                                                        {0, 0}, {64, 0x000200D5},         {0x000101A4, 0x0002FED4}, {0x000101A4, 0x0002FED4}, {&menu_curves[3], &menu_curves[3]}, NULL           },
    {0, 292,  {.label = LABEL_PRIMARY},                                                           {0, 0}, {0x000201B0, 65},         {0, 0},                   {0x000100FF, 512},        {&menu_curves[7], &menu_curves[7]}, NULL           },
    {0, 36,   {.label = LABEL_SECONDARY},                                                         {0, 0}, {0x000201B0, 89},         {0, 0},                   {0x000100FF, 512},        {&menu_curves[7], &menu_curves[7]}, NULL           },
    {0, 36,   {.label = LABEL_RESET},                                                             {0, 0}, {0x000201B0, 113},        {0, 0},                   {0x000100FF, 512},        {&menu_curves[7], &menu_curves[7]}, NULL           },
    {0, 36,   {.label = LABEL_LOGO},                                                              {0, 0}, {0x000201B0, 137},        {0, 0},                   {0x000100FF, 512},        {&menu_curves[7], &menu_curves[7]}, NULL           },
    {0, 36,   {.label = LABEL_FINISH},                                                            {0, 0}, {0x000201B0, 161},        {0, 0},                   {0x000100FF, 512},        {&menu_curves[7], &menu_curves[7]}, NULL           },
    {1, 17,   {.sprite = "Arrow"},                                                                {0, 0}, {0x000200B0, 0x00020078}, {0x0002FFC0, 0x00020078}, {0x0002FFC0, 0x00020078}, {&menu_curves[2], &menu_curves[2]}, NULL           },
    {1, 16,   {.sprite = "Arrow"},                                                                {0, 0}, {0x00020150, 0x00020078}, {0x00020240, 0x00020078}, {0x00020240, 0x00020078}, {&menu_curves[2], &menu_curves[2]}, NULL           },
    {2, 32,   {.preview = &menu_preview},                                                         {0, 0}, {0, 0},                   {0, 0},                   {0x000100FF, 512},        {&menu_curves[7], &menu_curves[7]}, NULL           },
    {4, 0,    {0},                                                                                {0, 0}, {0x000101FF, 0x0002001B}, {0x00010400, 0x0002001B}, {0x00010400, 0x0002001B}, {&menu_curves[4], &menu_curves[4]}, menu_children_1},
    {4, 0,    {0},                                                                                {0, 0}, {0, 0x000200D5},          {0x0000FC00, 0x000200D5}, {0x0000FC00, 0x000200D5}, {&menu_curves[4], &menu_curves[4]}, menu_children_2},
    {5, 32,   {.image = {0, 32, 96}},                                                             {0, 0}, {24, 80},                 {0, 0},                   {0x000100FF, 512},        {&menu_curves[7], &menu_curves[7]}, NULL           },
    {6, 32,   {.strip = {40, 40}},                                                                {0, 0}, {64, 128},                {0, 0},                   {0x000100FF, 512},        {&menu_curves[7], &menu_curves[7]}, NULL           },
    {3, 4256, {.gradient = {32, 32, 0, 0, {{0, 0, 255}, {0, 0, 255}, {0, 0, 255}, {0, 0, 255}}}}, {0, 0}, {72, 72},                 {0, 0},                   {0x000100FF, 512},        {&menu_curves[7], &menu_curves[7]}, NULL           },
    {1, 32,   {.sprite = "paint"},                                                                {0, 0}, {16, 0x00020078},         {0, 0},                   {0x000100FF, 512},        {&menu_curves[7], &menu_curves[7]}, NULL           },
    {3, 0,    {.gradient = {84, 4, 0, 0, {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}}}},          {0, 0}, {24, 177},                {0, 0},                   {0, 0},                   {&menu_curves[7], &menu_curves[7]}, NULL           },
    {3, 32,   {.gradient = {6, 115, 0, 0, {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}}}},         {0, 0}, {108, 66},                {0, 0},                   {0x000100FF, 512},        {&menu_curves[7], &menu_curves[7]}, NULL           },
};

static const MENU_OBJECT_DESC menu_screen_10[] = {
    {0, 0, {.label = LABEL_CONTROLLER_TITLE}, {0, 0}, {40, 0x0002001B},         {40, 0x0002012C},         {40, 0x0002012C},         {&menu_curves[3], &menu_curves[3]}, NULL           },
    {4, 0, {0},                               {0, 0}, {0x000101FF, 0x0002001B}, {0x00010400, 0x0002001B}, {0x00010400, 0x0002001B}, {&menu_curves[4], &menu_curves[4]}, menu_children_1},
    {4, 0, {0},                               {0, 0}, {0, 0x000200D5},          {0x0000FC00, 0x000200D5}, {0x0000FC00, 0x000200D5}, {&menu_curves[4], &menu_curves[4]}, menu_children_2},
};

static const MENU_OBJECT_DESC menu_screen_11[] = {
    {4, 0,   {0},                              {0, 0}, {0x000101E8, 0x000200CE}, {0x000101A4, 0x0002FED4}, {0x000101A4, 0x0002FED4}, {&menu_curves[3], &menu_curves[3]}, menu_children_0},
    {4, 0,   {0},                              {0, 0}, {0x000101E8, 0x000200DC}, {0x000101A4, 0x0002FED4}, {0x000101A4, 0x0002FED4}, {&menu_curves[3], &menu_curves[3]}, menu_children_3},
    {0, 0,   {.label = LABEL_LEAGUE_TITLE},    {0, 0}, {40, 0x0002001B},         {40, 0x0002012C},         {40, 0x0002012C},         {&menu_curves[3], &menu_curves[3]}, NULL           },
    {0, 132, {.label = LABEL_LEAGUE_MENU},     {0, 0}, {0x00020100, 101},        {1000, 0},                {1000, 0},                {&menu_curves[7], &menu_curves[7]}, NULL           },
    {0, 4,   {.label = LABEL_CONTINUE_LEAGUE}, {0, 0}, {0x00020100, 125},        {1000, 0},                {1000, 0},                {&menu_curves[7], &menu_curves[7]}, NULL           },
    {4, 0,   {0},                              {0, 0}, {0x000101FF, 0x0002001B}, {0x00010400, 0x0002001B}, {0x00010400, 0x0002001B}, {&menu_curves[4], &menu_curves[4]}, menu_children_1},
    {4, 0,   {0},                              {0, 0}, {0, 0x000200D5},          {0x0000FC00, 0x000200D5}, {0x0000FC00, 0x000200D5}, {&menu_curves[4], &menu_curves[4]}, menu_children_2},
};

static const MENU_OBJECT_DESC menu_screen_12[] = {
    {4, 0,   {0},                                {0, 0}, {0x000101E8, 0x000200CE}, {0x000101A4, 0x0002FED4}, {0x000101A4, 0x0002FED4}, {&menu_curves[3], &menu_curves[3]}, menu_children_0},
    {4, 0,   {0},                                {0, 0}, {0x000101E8, 0x000200DC}, {0x000101A4, 0x0002FED4}, {0x000101A4, 0x0002FED4}, {&menu_curves[3], &menu_curves[3]}, menu_children_3},
    {0, 0,   {.label = LABEL_LEAGUE_MENU_TITLE}, {0, 0}, {40, 0x0002001B},         {40, 0x0002012C},         {40, 0x0002012C},         {&menu_curves[3], &menu_curves[3]}, NULL           },
    {0, 132, {.label = LABEL_ROOKIE},            {0, 0}, {0x00020100, 65},         {1000, 0},                {0x0000FC18, 0},          {&menu_curves[7], &menu_curves[7]}, NULL           },
    {0, 4,   {.label = LABEL_SEMI_PRO},          {0, 0}, {0x00020100, 89},         {1000, 0},                {0x0000FC18, 0},          {&menu_curves[7], &menu_curves[7]}, NULL           },
    {0, 4,   {.label = LABEL_PRO},               {0, 0}, {0x00020100, 113},        {1000, 0},                {0x0000FC18, 0},          {&menu_curves[7], &menu_curves[7]}, NULL           },
    {0, 4,   {.label = LABEL_ENDURANCE},         {0, 0}, {0x00020100, 137},        {1000, 0},                {0x0000FC18, 0},          {&menu_curves[7], &menu_curves[7]}, NULL           },
    {0, 4,   {.label = LABEL_ARENA},             {0, 0}, {0x00020100, 161},        {1000, 0},                {0x0000FC18, 0},          {&menu_curves[7], &menu_curves[7]}, NULL           },
    {4, 0,   {0},                                {0, 0}, {0x000101FF, 0x0002001B}, {0x00010400, 0x0002001B}, {0x00010400, 0x0002001B}, {&menu_curves[4], &menu_curves[4]}, menu_children_1},
    {4, 0,   {0},                                {0, 0}, {0, 0x000200D5},          {0x0000FC00, 0x000200D5}, {0x0000FC00, 0x000200D5}, {&menu_curves[4], &menu_curves[4]}, menu_children_2},
};

static const MENU_OBJECT_DESC menu_screen_13[] = {
    {4, 0, {0}, {0, 0}, {0x000101FF, 0x0002001B}, {0x00010400, 0x0002001B}, {0x00010400, 0x0002001B}, {&menu_curves[4], &menu_curves[4]}, menu_children_1},
    {4, 0, {0}, {0, 0}, {0, 0x000200D5},          {0x0000FC00, 0x000200D5}, {0x0000FC00, 0x000200D5}, {&menu_curves[4], &menu_curves[4]}, menu_children_2},
};

static const MENU_OBJECT_DESC menu_screen_14[] = {
    {0, 0, {.label = LABEL_SINGLE_EVENT}, {0, 0}, {40, 0x0002001B},         {40, 0x0002012C},         {40, 0x0002012C},         {&menu_curves[3], &menu_curves[3]}, NULL           },
    {0, 4, {.label = LABEL_CIRCUIT},      {0, 0}, {0x00020100, 101},        {0, 0},                   {0x0000FC18, 0},          {&menu_curves[7], &menu_curves[7]}, NULL           },
    {0, 4, {.label = LABEL_BOWL},         {0, 0}, {0x00020100, 125},        {0, 0},                   {0x0000FC18, 0},          {&menu_curves[7], &menu_curves[7]}, NULL           },
    {4, 0, {0},                           {0, 0}, {0x000101FF, 0x0002001B}, {0x00010400, 0x0002001B}, {0x00010400, 0x0002001B}, {&menu_curves[4], &menu_curves[4]}, menu_children_1},
    {4, 0, {0},                           {0, 0}, {0, 0x000200D5},          {0x0000FC00, 0x000200D5}, {0x0000FC00, 0x000200D5}, {&menu_curves[4], &menu_curves[4]}, menu_children_2},
};

static const MENU_OBJECT_DESC menu_screen_15[] = {
    {0, 0,   {.label = LABEL_SPLIT_TITLE},  {0, 0}, {40, 0x0002001B},         {40, 0x0002012C},         {40, 0x0002012C},         {&menu_curves[3], &menu_curves[3]}, NULL           },
    {4, 0,   {0},                           {0, 0}, {0x000101E8, 0x000200CE}, {0x000101A4, 0x0002FED4}, {0x000101A4, 0x0002FED4}, {&menu_curves[3], &menu_curves[3]}, menu_children_0},
    {4, 0,   {0},                           {0, 0}, {0x000101E8, 0x000200DC}, {0x000101A4, 0x0002FED4}, {0x000101A4, 0x0002FED4}, {&menu_curves[3], &menu_curves[3]}, menu_children_3},
    {0, 132, {.label = LABEL_TEAM},         {0, 0}, {0x00020100, 53},         {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[7], &menu_curves[7]}, NULL           },
    {0, 4,   {.label = LABEL_HEAD_TO_HEAD}, {0, 0}, {0x00020100, 77},         {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[7], &menu_curves[7]}, NULL           },
    {0, 4,   {.label = LABEL_CHASE},        {0, 0}, {0x00020100, 101},        {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[7], &menu_curves[7]}, NULL           },
    {0, 4,   {.label = LABEL_CHICKEN},      {0, 0}, {0x00020100, 125},        {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[7], &menu_curves[7]}, NULL           },
    {0, 4,   {.label = LABEL_LAST_MAN},     {0, 0}, {0x00020100, 149},        {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[7], &menu_curves[7]}, NULL           },
    {0, 4,   {.label = LABEL_SUICIDE},      {0, 0}, {0x00020100, 173},        {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[7], &menu_curves[7]}, NULL           },
    {4, 0,   {0},                           {0, 0}, {0x000101FF, 0x0002001B}, {0x00010400, 0x0002001B}, {0x00010400, 0x0002001B}, {&menu_curves[4], &menu_curves[4]}, menu_children_1},
    {4, 0,   {0},                           {0, 0}, {0, 0x000200D5},          {0x0000FC00, 0x000200D5}, {0x0000FC00, 0x000200D5}, {&menu_curves[4], &menu_curves[4]}, menu_children_2},
};

static const MENU_OBJECT_DESC menu_screen_16[] = {
    {0, 0,   {.label = LABEL_SPLIT_CAR_TITLE}, {0, 0}, {40, 0x0002001B},         {40, 0x0002012C},         {40, 0x0002012C},         {&menu_curves[3], &menu_curves[3]}, NULL           },
    {4, 0,   {0},                              {0, 0}, {0x000101E8, 0x000200CE}, {0x000101A4, 0x0002FED4}, {0x000101A4, 0x0002FED4}, {&menu_curves[3], &menu_curves[3]}, menu_children_0},
    {4, 0,   {0},                              {0, 0}, {0x000101E8, 0x000200DC}, {0x000101A4, 0x0002FED4}, {0x000101A4, 0x0002FED4}, {&menu_curves[3], &menu_curves[3]}, menu_children_3},
    {0, 0,   {.label = LABEL_CAR_NAME},        {0, 0}, {320, 0x0002001B},        {204, 0x0002012C},        {204, 0x0002012C},        {&menu_curves[3], &menu_curves[3]}, NULL           },
    {4, 0,   {0},                              {0, 0}, {0x000101FF, 0x0002001B}, {0x00010400, 0x0002001B}, {0x00010400, 0x0002001B}, {&menu_curves[4], &menu_curves[4]}, menu_children_1},
    {4, 0,   {0},                              {0, 0}, {0, 0x000200D5},          {0x0000FC00, 0x000200D5}, {0x0000FC00, 0x000200D5}, {&menu_curves[4], &menu_curves[4]}, menu_children_2},
    {0, 0,   {.label = LABEL_ACCELERATION},    {0, 0}, {32, 150},                {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[3], &menu_curves[3]}, NULL           },
    {0, 0,   {.label = LABEL_SPEED},           {0, 0}, {32, 162},                {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[3], &menu_curves[3]}, NULL           },
    {0, 0,   {.label = LABEL_HANDLING},        {0, 0}, {32, 174},                {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[3], &menu_curves[3]}, NULL           },
    {0, 0,   {.label = LABEL_ARMOR},           {0, 0}, {32, 186},                {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[3], &menu_curves[3]}, NULL           },
    {1, 145, {.sprite = "Arrow"},              {0, 0}, {0, 0x00020078},          {0x0002FFC0, 0x00020078}, {0x0002FFC0, 0x00020078}, {&menu_curves[2], &menu_curves[2]}, NULL           },
    {1, 8,   {.sprite = "Arrow"},              {0, 0}, {0x000101FF, 0x00020078}, {0x00020240, 0x00020078}, {0x00020240, 0x00020078}, {&menu_curves[2], &menu_curves[2]}, NULL           },
    {2, 32,  {.preview = &menu_preview},       {0, 0}, {0, 0},                   {0, 0},                   {0x000100FF, 512},        {&menu_curves[7], &menu_curves[7]}, NULL           },
    {0, 272, {.label = LABEL_LOCKED},          {0, 0}, {0x00020100, 0x00020078}, {0, 0},                   {0x000100FF, 512},        {&menu_curves[7], &menu_curves[7]}, NULL           },
};

static const MENU_OBJECT_DESC menu_screen_17[] = {
    {0, 0, {.label = LABEL_NAME_TITLE},    {0, 0}, {40, 0x0002001B},         {40, 0x0002012C},         {40, 0x0002012C},         {&menu_curves[3], &menu_curves[3]}, NULL            },
    {4, 0, {0},                            {0, 0}, {0x000101E8, 0x000200CE}, {0x000101A4, 0x0002FED4}, {0x000101A4, 0x0002FED4}, {&menu_curves[3], &menu_curves[3]}, menu_children_0 },
    {4, 0, {0},                            {0, 0}, {0x000101E8, 0x000200DC}, {0x000101A4, 0x0002FED4}, {0x000101A4, 0x0002FED4}, {&menu_curves[3], &menu_curves[3]}, menu_children_3 },
    {0, 4, {.label = LABEL_KEY_A},         {0, 0}, {61, 60},                 {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[7], &menu_curves[7]}, NULL            },
    {0, 4, {.label = LABEL_KEY_B},         {0, 0}, {101, 60},                {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[7], &menu_curves[7]}, NULL            },
    {0, 4, {.label = LABEL_KEY_C},         {0, 0}, {141, 60},                {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[7], &menu_curves[7]}, NULL            },
    {0, 4, {.label = LABEL_KEY_D},         {0, 0}, {181, 60},                {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[7], &menu_curves[7]}, NULL            },
    {0, 4, {.label = LABEL_KEY_E},         {0, 0}, {221, 60},                {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[7], &menu_curves[7]}, NULL            },
    {0, 4, {.label = LABEL_KEY_F},         {0, 0}, {261, 60},                {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[7], &menu_curves[7]}, NULL            },
    {0, 4, {.label = LABEL_KEY_G},         {0, 0}, {301, 60},                {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[7], &menu_curves[7]}, NULL            },
    {0, 4, {.label = LABEL_KEY_H},         {0, 0}, {341, 60},                {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[7], &menu_curves[7]}, NULL            },
    {0, 4, {.label = LABEL_KEY_I},         {0, 0}, {381, 60},                {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[7], &menu_curves[7]}, NULL            },
    {0, 4, {.label = LABEL_KEY_J},         {0, 0}, {421, 60},                {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[7], &menu_curves[7]}, NULL            },
    {0, 4, {.label = LABEL_KEY_K},         {0, 0}, {61, 100},                {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[7], &menu_curves[7]}, NULL            },
    {0, 4, {.label = LABEL_KEY_L},         {0, 0}, {101, 100},               {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[7], &menu_curves[7]}, NULL            },
    {0, 4, {.label = LABEL_KEY_M},         {0, 0}, {141, 100},               {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[7], &menu_curves[7]}, NULL            },
    {0, 4, {.label = LABEL_KEY_N},         {0, 0}, {181, 100},               {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[7], &menu_curves[7]}, NULL            },
    {0, 4, {.label = LABEL_KEY_O},         {0, 0}, {221, 100},               {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[7], &menu_curves[7]}, NULL            },
    {0, 4, {.label = LABEL_KEY_P},         {0, 0}, {261, 100},               {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[7], &menu_curves[7]}, NULL            },
    {0, 4, {.label = LABEL_KEY_Q},         {0, 0}, {301, 100},               {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[7], &menu_curves[7]}, NULL            },
    {0, 4, {.label = LABEL_KEY_R},         {0, 0}, {341, 100},               {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[7], &menu_curves[7]}, NULL            },
    {0, 4, {.label = LABEL_KEY_S},         {0, 0}, {381, 100},               {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[7], &menu_curves[7]}, NULL            },
    {0, 4, {.label = LABEL_KEY_T},         {0, 0}, {421, 100},               {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[7], &menu_curves[7]}, NULL            },
    {0, 4, {.label = LABEL_KEY_U},         {0, 0}, {61, 140},                {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[7], &menu_curves[7]}, NULL            },
    {0, 4, {.label = LABEL_KEY_V},         {0, 0}, {101, 140},               {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[7], &menu_curves[7]}, NULL            },
    {0, 4, {.label = LABEL_KEY_W},         {0, 0}, {141, 140},               {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[7], &menu_curves[7]}, NULL            },
    {0, 4, {.label = LABEL_KEY_X},         {0, 0}, {181, 140},               {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[7], &menu_curves[7]}, NULL            },
    {0, 4, {.label = LABEL_KEY_Y},         {0, 0}, {221, 140},               {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[7], &menu_curves[7]}, NULL            },
    {0, 4, {.label = LABEL_KEY_Z},         {0, 0}, {261, 140},               {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[7], &menu_curves[7]}, NULL            },
    {0, 4, {.label = LABEL_KEY_SPACE},     {0, 0}, {301, 140},               {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[7], &menu_curves[7]}, NULL            },
    {0, 4, {.label = LABEL_KEY_STAR},      {0, 0}, {341, 140},               {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[7], &menu_curves[7]}, NULL            },
    {0, 4, {.label = LABEL_KEY_BACKSPACE}, {0, 0}, {381, 140},               {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[7], &menu_curves[7]}, NULL            },
    {0, 4, {.label = LABEL_KEY_ACCEPT},    {0, 0}, {421, 140},               {0x0000FC18, 0x0000FC18}, {0x0000FC18, 0x0000FC18}, {&menu_curves[7], &menu_curves[7]}, NULL            },
    {4, 0, {0},                            {0, 0}, {0x00020088, 0x000200B4}, {1024, 0},                {1024, 0},                {&menu_curves[7], &menu_curves[7]}, menu_children_10},
    {4, 0, {0},                            {0, 0}, {120, 170},               {1024, 0},                {1024, 0},                {&menu_curves[7], &menu_curves[7]}, menu_children_11},
    {4, 0, {0},                            {0, 0}, {0x000101FF, 0x0002001B}, {0x00010400, 0x0002001B}, {0x00010400, 0x0002001B}, {&menu_curves[4], &menu_curves[4]}, menu_children_1 },
    {4, 0, {0},                            {0, 0}, {0, 0x000200D5},          {0x0000FC00, 0x000200D5}, {0x0000FC00, 0x000200D5}, {&menu_curves[4], &menu_curves[4]}, menu_children_2 },
};

static const MENU_OBJECT_DESC menu_screen_18[] = {
    {4, 0, {0},                           {0, 0}, {0x000101E8, 0x000200D5}, {0x000101A4, 0x0002FED4}, {0x000101A4, 0x0002FED4}, {&menu_curves[3], &menu_curves[3]}, menu_children_3},
    {0, 0, {.label = LABEL_SCORES_HELP},  {0, 0}, {88, 0x000200D5},         {0x000101A4, 0x0002FED4}, {0x000101A4, 0x0002FED4}, {&menu_curves[3], &menu_curves[3]}, NULL           },
    {0, 0, {.label = LABEL_SCORES_TITLE}, {0, 0}, {40, 0x0002001B},         {40, 0x0002012C},         {40, 0x0002012C},         {&menu_curves[3], &menu_curves[3]}, NULL           },
    {4, 0, {0},                           {0, 0}, {0x000101FF, 0x0002001B}, {0x00010400, 0x0002001B}, {0x00010400, 0x0002001B}, {&menu_curves[4], &menu_curves[4]}, menu_children_1},
    {4, 0, {0},                           {0, 0}, {0, 0x000200D5},          {0x0000FC00, 0x000200D5}, {0x0000FC00, 0x000200D5}, {&menu_curves[4], &menu_curves[4]}, menu_children_2},
};

static const MENU_OBJECT_DESC menu_screen_19[] = {
    {0, 256, {.label = LABEL_CARD_SLOT}, {0, 0}, {40, 0x0002001B},         {40, 0x0002012C},         {40, 0x0002012C},         {&menu_curves[3], &menu_curves[3]}, NULL           },
    {4, 0,   {0},                        {0, 0}, {0x000101E8, 0x000200D5}, {0x000101A4, 0x0002FED4}, {0x000101A4, 0x0002FED4}, {&menu_curves[3], &menu_curves[3]}, menu_children_0},
    {4, 0,   {0},                        {0, 0}, {0x000101FF, 0x0002001B}, {0x00010400, 0x0002001B}, {0x00010400, 0x0002001B}, {&menu_curves[4], &menu_curves[4]}, menu_children_1},
    {4, 0,   {0},                        {0, 0}, {0, 0x000200D5},          {0x0000FC00, 0x000200D5}, {0x0000FC00, 0x000200D5}, {&menu_curves[4], &menu_curves[4]}, menu_children_2},
    {0, 132, {.label = LABEL_SAVE},      {0, 0}, {0x00020100, 89},         {0x0000FC18, 0},          {0x0000FC18, 0},          {&menu_curves[7], &menu_curves[7]}, NULL           },
    {0, 4,   {.label = LABEL_LOAD},      {0, 0}, {0x00020100, 113},        {0x0000FC18, 0},          {0x0000FC18, 0},          {&menu_curves[7], &menu_curves[7]}, NULL           },
    {0, 4,   {.label = LABEL_EXIT},      {0, 0}, {0x00020100, 137},        {0x0000FC18, 0},          {0x0000FC18, 0},          {&menu_curves[7], &menu_curves[7]}, NULL           },
};

static const MENU_OBJECT_DESC menu_screen_20[] = {
    {4, 0, {0}, {0, 0}, {0x000101E8, 0x000200D5}, {0x000101A4, 0x0002FED4}, {0x000101A4, 0x0002FED4}, {&menu_curves[3], &menu_curves[3]}, menu_children_0},
    {4, 0, {0}, {0, 0}, {0x000101FF, 0x0002001B}, {0x00010400, 0x0002001B}, {0x00010400, 0x0002001B}, {&menu_curves[4], &menu_curves[4]}, menu_children_1},
    {4, 0, {0}, {0, 0}, {0, 0x000200D5},          {0x0000FC00, 0x000200D5}, {0x0000FC00, 0x000200D5}, {&menu_curves[4], &menu_curves[4]}, menu_children_2},
};

static const MENU_OBJECT_DESC menu_cursor_parts[] = {
    {1, 96,  {.sprite = "buttonend"},                                                       {0, 0}, {0, 0}, {0, 0}, {0, 0}, {&menu_curves[0], &menu_curves[1]}, NULL},
    {1, 96,  {.sprite = "button"},                                                          {0, 0}, {0, 0}, {0, 0}, {0, 0}, {&menu_curves[0], &menu_curves[1]}, NULL},
    {1, 96,  {.sprite = "button"},                                                          {0, 0}, {0, 0}, {0, 0}, {0, 0}, {&menu_curves[0], &menu_curves[1]}, NULL},
    {1, 96,  {.sprite = "buttonend"},                                                       {0, 0}, {0, 0}, {0, 0}, {0, 0}, {&menu_curves[0], &menu_curves[1]}, NULL},
    {3, 112, {.gradient = {90, 30, 0, 0, {{0, 0, 32}, {0, 0, 32}, {0, 0, 16}, {0, 0, 0}}}}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {&menu_curves[0], &menu_curves[1]}, NULL},
};

static MENU_OBJECT_DESC multiplayer_menu[5];
#if USE_NET
static MENU_OBJECT_DESC server_menu[19], keyboard_menu[47];
static uint32 chat_index, footer_index;

void menu_chat_hint(uint32 center_y)
{
    MENU_OBJECT *hint = menu_objects.node + chat_index;
    hint[0].blink = hint[1].blink = center_y ? 0 : 0x8000;
    if (center_y)
    {
        MENU_OBJECT_DESC *label = hint->desc;
        label->start[1] = label->pos[1] = label->end[1] = 0x00020000 | center_y;
    }
}

static const MENU_CHILD chat_hint[] = {
    {0, 0, {.label = LABEL_NET_CHAT}, {320, 213}},
    {1, 0, {.sprite = "square"}, {0x2000FFFD, 0x0000FFFD}},
    {8},
};
#endif

static void multiplayer_layout(uint32 mode)
{
    if (mode == 21)
    {
        memcpy(multiplayer_menu, menu_screen_14, sizeof(multiplayer_menu));
        multiplayer_menu[0].content.label = LABEL_NET_TITLE;
        menu_labels[LABEL_NET_TITLE] = menu_labels[LABEL_MULTIPLAYER];
        menu_labels[LABEL_NET_TITLE].font = 1;
        menu_labels[LABEL_NET_TITLE].style = 0;
        multiplayer_menu[1].content.label = LABEL_ONLINE;
        multiplayer_menu[2].content.label = LABEL_TWO_PLAYER;
    }
#if USE_NET
    if (mode == 22)
    {
        for (uint32 i = 0; i < 16; ++i)
        {
            // use the alternating entrances and paired delays from options
            server_menu[i] = i ? menu_screen_2[5 + (i - 1) % 6] : menu_screen_14[0];
            server_menu[i].content.label = LABEL_NET_TITLE + i;
            MENU_LABEL *label = menu_labels + LABEL_NET_TITLE + i;
            *label = menu_labels[i ? LABEL_CIRCUIT : LABEL_SINGLE_EVENT];
            label->text[game_selection.language] = " ";
        }
        server_menu[16] = menu_screen_14[3];
        server_menu[17] = menu_screen_14[4];
        server_menu[17].pos[0] = 0x000101DC;
        server_menu[17].start[0] = server_menu[17].end[0] = 0x0001FDDC;
        server_menu[17].children = chat_hint;
        server_menu[18] = menu_screen_14[4];
        menu_last_sel[22] = 0;
    }
    if (mode == 23)
    {
        static const char digits[10][2] = {"0", "1", "2", "3", "4", "5", "6", "7", "8", "9"};
        memcpy(keyboard_menu, menu_screen_17, 3 * sizeof(*keyboard_menu));
        for (uint32 i = 0; i < 40; ++i)
        {
            MENU_OBJECT_DESC *key = keyboard_menu + 3 + i;
            *key = menu_screen_17[3 + i % 30];
            key->pos[1] = 43 + 30 * (i / 10);
            if (i >= 30)
            {
                key->content.label = LABEL_NET_DIGIT + i - 30;
                menu_labels[key->content.label] = menu_labels[LABEL_KEY_A];
                menu_labels[key->content.label].text[game_selection.language] = digits[i - 30];
            }
        }
        memcpy(keyboard_menu + 43, menu_screen_17 + 33, 4 * sizeof(*keyboard_menu));
        if (online_chat_editing())
        {
            keyboard_menu[43] = menu_screen_14[1];
            keyboard_menu[43].pos[1] = 177;
            keyboard_menu[43].flags = 0;
            keyboard_menu[43].content.label = LABEL_NET_INPUT;
            menu_labels[LABEL_NET_INPUT] = menu_labels[LABEL_CIRCUIT];
        }
        menu_last_sel[23] = 0;
    }
#endif
}

static void lan_menu_input(MENU_LABEL_ID object)
{
    uint32 buttons = pad_inputs[0].pressed;
    for (uint32 i = 0; i < menu_nav.count; ++i)
    {
        MENU_OBJECT *row = menu_objects.node + menu_nav.object_ref[i] - 1;
        if (row->desc->content.label == LABEL_TWO_PLAYER)
            row->disabled = pad_inputs[1].type == 255;
    }
    if (buttons & 0x1000)
    {
        audio_play_menu_sound(1);
#if USE_NET
        online_transition(0);
#else
        menu_flow.scr = 0;
        menu_open(0);
#endif
    }
    else if (buttons & 0x4008)
    {
        audio_play_menu_sound(0);
        if (object == LABEL_TWO_PLAYER)
        {
            if (pad_inputs[1].type == 255)
                return;
            menu_flow.action = 1;
            menu_flow.next_scr = 7;
        }
#if USE_NET
        else
            online_browser();
#endif
    }
}

static const MENU_SCREEN menu_screens[] = {
    {main_menu_init,             main_menu_update,            menu_screen_0,    sizeof(menu_screen_0) / sizeof(*menu_screen_0)},
    {NULL,                       language_menu_input,         menu_screen_1,    7                                             },
    {NULL,                       options_menu_input,          menu_screen_2,    11                                            },
    {track_menu_init,            track_menu_input,            menu_screen_3,    12                                            },
    {vehicle_menu_init,          vehicle_menu_input,          menu_screen_4,    15                                            },
    {screen_menu_init,           screen_menu_input,           menu_screen_5,    8                                             },
    {sound_menu_init,            sound_menu_input,            menu_screen_6,    11                                            },
    {mode_menu_init,             mode_menu_update,            menu_screen_7,    11                                            },
    {NULL,                       settings_menu_input,         menu_screen_8,    11                                            },
    {paint_menu_init,            paint_menu_input,            menu_screen_9,    22                                            },
    {NULL,                       NULL,                        menu_screen_10,   3                                             },
    {league_progress_menu_init,  league_progress_menu_input,  menu_screen_11,   7                                             },
    {league_selection_menu_init, league_selection_menu_input, menu_screen_12,   10                                            },
    {unlock_notice_menu_init,    unlock_notice_menu_input,    menu_screen_13,   2                                             },
    {NULL,                       single_event_menu_input,     menu_screen_14,   5                                             },
    {split_mode_menu_init,       split_mode_menu_input,       menu_screen_15,   11                                            },
    {split_vehicle_menu_init,    split_vehicle_menu_input,    menu_screen_16,   14                                            },
    {player_name_menu_init,      player_name_menu_input,      menu_screen_17,   37                                            },
    {NULL,                       high_scores_menu_input,      menu_screen_18,   5                                             },
    {card_menu_init,             card_menu_update,            menu_screen_19,   7                                             },
    {controller_menu_init,       controller_menu_input,       menu_screen_20,   3                                             },
    {NULL,                       lan_menu_input,              multiplayer_menu, 5                                             },
#if USE_NET
    {NULL,                       NULL,                        server_menu,      19                                            },
    {NULL,                       NULL,                        keyboard_menu,    47                                            },
#endif
};

void menu_object_packets_init(void)
{
    FUNCTION_MARKER(0x8009B3E0, "PRES.BIN");
    uint32 index;
    const TEXTURE_RECORD *texture;
    {
        sint32 registered = gpu_register_packet_range(&menu_object_packets, sizeof(menu_object_packets));
        XASSERT(registered);
    }
    for (index = 0; index < 256; ++index)
    {
        POLY_FT4 *packet = menu_object_packets.sprite + index;
        setPolyFT4(packet);
        setSemiTrans(packet, 0);
        setShadeTex(packet, 0);
    }
    texture = texture_lookup("shadow");
    for (index = 0; index < 256; ++index)
    {
        POLY_GT4 *packet = menu_object_packets.gradient + index;
        setPolyGT4(packet);
        setShadeTex(packet, 0);
        packet->p[1].attr = texture->tpage;
        packet->p[0].attr = texture->clut;
        setUV4(packet, texture->u, texture->v, (uint8)((uint32)texture->w + texture->u + 255u), texture->v, texture->u, (uint8)((uint32)texture->h + texture->v + 255u), (uint8)((uint32)texture->w + texture->u + 255u), (uint8)((uint32)texture->h + texture->v + 255u));
    }
}

void menu_open(uint32 mode)
{
    FUNCTION_MARKER(0x8009EF04, "PRES.BIN");
    uint32 value;
    const MENU_SCREEN *screen = &menu_screens[mode];
    multiplayer_layout(mode);
    const MENU_OBJECT_DESC *object;
    const MENU_CURVE *curve;
    uint32 index, count, candidate, left, right;
    MENU_OBJECT_DESC *copy;
    XASSERT(game_selection.language < 5 && game_settings.language < 5);
    menu_flow.anim_phase = 0;
    hd_menu_reset();
    menu_objects.count = 0;
    menu_option_count = 0;
    menu_objects.cursor_visible = 1;
    menu_flow.action = 0;
    for (index = 0; (sint32)index < (sint32)screen->count; ++index)
    {
        menu_nav.object_ref[index] = 0;
    }
    menu_nav.count = 0;
    for (index = 0; index < screen->count; ++index)
    {
        object = screen->objects + index;
#if USE_NET
        if (mode == 23 && index == 43 && online_chat_editing())
            menu_nav.grp[1] = menu_objects.count;
        if (mode == 22 && object->children == menu_children_2)
            footer_index = menu_objects.count;
        if (mode == 22 && object->children == chat_hint)
            chat_index = menu_objects.count;
        if (mode == 23 && (index == 1 || index == 2 || (index == 44 && online_chat_editing())))
            continue;
#endif
#if !USE_NET
        if (mode == 21 && index == 1)
            continue;
#endif
        /* Omit LOAD/SAVE and SCREEN CONFIGURATION from navigation and rendering */
        if (mode == 2 && (index == 5 || index == 7))
            continue;
        uint32 first = menu_objects.count;
        menu_object_create(object);
        if (online_selecting() && (index == 1 || index == 2 || (mode == 4 && index == 3)))
        {
            for (uint32 j = first; j < menu_objects.count; ++j)
                menu_objects.node[j].blink = 0x8000;
        }
        if (mode == 2 && object->flags & 4)
        {
            /* Close the removed rows while keeping the four options centered */
            value = index == 6 ? 0 : 24;
            copy = menu_objects.node[menu_objects.count - 1].desc;
            copy->pos[1] = copy->pos[1] & 0xFFFF0000 | (uint16)((uint16)copy->pos[1] - value);
            copy->start[1] = copy->start[1] & 0xFFFF0000 | (uint16)((uint16)copy->start[1] - value);
            copy->end[1] = copy->end[1] & 0xFFFF0000 | (uint16)((uint16)copy->end[1] - value);
        }
    }
    count = menu_option_count;
    for (index = 0; (sint32)index < (sint32)count; ++index)
    {
        menu_option_refresh(menu_options[index]);
    }
    if (screen->init)
        screen->init();
    value = menu_flow.scr;
    if (value != 17)
    {
        value = menu_last_sel[value];
        if (mode == 2 && value >= menu_nav.count)
            value = 0;
        menu_nav.sel = value;
        menu_nav.prev = value;
    }
    count = menu_objects.count;
    for (index = 0; (sint32)index < (sint32)count; ++index)
    {
        if (menu_objects.node[index].parent)
            continue;
        copy = menu_objects.node[index].desc;
        if (copy->pos[0] & 0xFF000000)
            continue;
        if (copy->pos[1] & 0xFF000000)
            continue;
        curve = copy->curve[0];
        value = curve->rate[0];
        XASSERT(value);
        left = 1048576 / (sint32)value;
        value = curve->rate[1];
        XASSERT(value);
        right = 1048576 / (sint32)value;
        if ((sint32)left < (sint32)right)
            left = right;
        candidate = ((copy->delay[0] + 2) << 8) + left;
        if ((sint32)menu_flow.transition_ticks < (sint32)candidate)
            menu_flow.transition_ticks = candidate;
    }
    menu_cursor_create();
}

static void menu_cursor_create(void)
{
    FUNCTION_MARKER(0x8009C23C, "PRES.BIN");
    uint32 base, index;
    if (!menu_nav.count)
        return;
    menu_nav.cursor_first = menu_objects.count;
    for (index = 0; index < 5; ++index)
    {
        menu_object_create(menu_cursor_parts + index);
    }
    base = menu_nav.cursor_first;
    for (index = 0; index < 5; ++index)
    {
        menu_objects.node[base + index].phase[1] = 4096;
    }
    menu_cursor_update();
}

void menu_object_apply_flags(sint32 flags, MENU_OBJECT *entry)
{
    FUNCTION_MARKER(0x800A0240, "PRES.BIN");
    uint32 bits = flags, count;
    if (!(bits << 16))
        return;
    if (bits & 4)
    {
        count = menu_nav.count;
        menu_nav.object_ref[count] = menu_objects.count;
        menu_nav.count = count + 1;
    }
    if (bits & 8 && !(entry->blink & 0x7FFF))
        entry->blink = 24;
    if (bits & 16)
        entry->blink = 0x8000;
    if (bits & 32 && !menu_flow.anim_phase)
    {
        entry->phase[0] = 4096;
        entry->phase[1] = 4096;
    }
    if (bits & 64 && menu_flow.anim_phase == 1)
    {
        entry->phase[0] = 4096;
        entry->phase[1] = 4096;
    }
    if (bits & 128)
        menu_nav.grp[0] = menu_objects.count - 1;
    if (bits & 256)
        menu_nav.grp[1] = menu_objects.count - 1;
    if (bits & 512)
        entry->blink = 0;
    if (bits & 4096)
    {
        setSemiTrans(entry->packet.gradient, 0);
        setSemiTrans(entry->packet.gradient + 1, 0);
    }
}

static void menu_object_create(const MENU_OBJECT_DESC *object)
{
    FUNCTION_MARKER(0x8009C35C, "PRES.BIN");
    MENU_OBJECT *entry = menu_objects.node + menu_objects.count;
    uint32 type, data, count, index;
    const TEXTURE_RECORD *tex;
    uint32 u0, u1, u2, u3, v0, v1, v2, v3;
    memset(entry, 0, sizeof(*entry));
    type = (sint32)(sint16)object->type;
    if (type < 8 && type != 4)
    {
        entry->desc = menu_objects.desc + menu_objects.count;
        *entry->desc = *object;
    }
    switch (type)
    {
        case 0u:
        {
            MENU_LABEL_ID id = object->content.label;
            const MENU_LABEL *label = &menu_labels[id];
            entry->phase[0] = 0;
            entry->phase[1] = 0;
            entry->delay = object->delay[0];
            index = label->font & 0x7F;
            XASSERT(index < 3);
            entry->size[1] = menu_fonts.row[index].cell_h + menu_fonts.row[index].baseline;
            entry->size[0] = menu_text_half_width(index, label->text[game_selection.language]) << 1;
            for (index = 0; index < sizeof(menu_bindings) / sizeof(menu_bindings[0]); ++index)
            {
                const MENU_OPTION *option = menu_bindings + index;
                if (option->value_id != id)
                    continue;
                XASSERT(menu_option_count < sizeof(menu_options) / sizeof(menu_options[0]));
                menu_options[menu_option_count++] = option;
                menu_option_refresh(option);
                break;
            }
            entry->pos[1] = 0x4000;
            entry->pos[0] = 0x4000;
            menu_objects.count += 1;
            break;
        }
        case 1u:
            tex = texture_lookup(object->content.sprite);
            entry->tex = tex;
            entry->delay = object->delay[0];
            entry->phase[0] = 0;
            entry->phase[1] = 0;
            entry->color[0] = 128;
            entry->color[1] = 128;
            entry->color[2] = 128;
            count = tex->w;
            entry->size[0] = count;
            if (!count)
                entry->size[0] = 256;
            entry->size[1] = tex->h;
            entry->packet.sprite = menu_object_packets.sprite + menu_objects.count * 2;
            u0 = tex->u;
            u1 = u0 + tex->w - 1;
            u2 = u0;
            u3 = u1;
            v0 = tex->v;
            v1 = v0;
            v2 = v0 + tex->h - 1;
            v3 = v2;
            if (entry->desc->flags & 1)
            {
                uint32 temporary = u0;
                u0 = u1;
                u1 = temporary;
                u2 = u0;
                u3 = u1;
            }
            if (entry->desc->flags & 2)
            {
                uint32 temporary = v0;
                v0 = v2;
                v2 = temporary;
                v1 = v0;
                v3 = v2;
            }
            for (index = 0; index < 2; ++index)
            {
                POLY_FT4 *packet = entry->packet.sprite + index;
                packet->p[1].attr = tex->tpage;
                packet->p[0].attr = tex->clut;
                setUV4(packet, u0, v0, u1, v1, u2, v2, u3, v3);
            }
            entry->pos[1] = 0x4000;
            entry->pos[0] = 0x4000;
            menu_objects.count += 1;
            break;
        case 2u:
            count = menu_objects.count;
            entry->delay = object->delay[0];
            entry->phase[0] = 0;
            entry->phase[1] = 0;
            entry->size[0] = 256;
            entry->size[1] = 256;
            entry->angle.bits[2] = 0;
            entry->angle.bits[1] = 0;
            entry->angle.bits[0] = 0;
            data = object->content.preview->depth;
            menu_objects.count = count + 1;
            entry->pos[1] = 0x4000;
            entry->pos[0] = 0x4000;
            entry->pos[2] = data;
            break;
        case 3u:
            tex = texture_lookup("Shadow");
            entry->tex = tex;
            entry->delay = object->delay[0];
            entry->phase[0] = 0;
            entry->phase[1] = 0;
            entry->size[0] = object->content.gradient.width;
            entry->packet.gradient = menu_object_packets.gradient + menu_objects.count * 2;
            entry->size[1] = object->content.gradient.height;
            setSemiTrans(entry->packet.gradient, 1);
            setSemiTrans(menu_object_packets.gradient + menu_objects.count * 2u + 1u, 1);
            entry->pos[1] = 0x4000;
            entry->pos[0] = 0x4000;
            menu_objects.count += 1;
            break;
        case 4u:
        {
            const MENU_CHILD *part = object->children;
            for (; part->type != 8; ++part)
            {
                MENU_OBJECT_DESC child = *object;
                child.type = part->type;
                child.flags = part->flags;
                child.content = part->content;
                child.children = NULL;
                if (part != object->children)
                {
                    child.pos[0] = part->pos[0];
                    child.pos[1] = part->pos[1];
                }
                menu_object_create(&child);
                if (part != object->children)
                    menu_objects.node[menu_objects.count - 1].parent = entry;
            }
            break;
        }
        case 5u:
        case 6u:
            count = menu_objects.count;
            entry->phase[0] = 0;
            entry->phase[1] = 0;
            entry->delay = object->delay[0];
            if (type == 5)
            {
                entry->size[0] = object->content.image.width;
                data = object->content.image.height;
            }
            else
            {
                entry->size[0] = object->content.strip[0];
                data = object->content.strip[1];
            }
            menu_objects.count = count + 1;
            entry->pos[1] = 0x4000;
            entry->pos[0] = 0x4000;
            entry->size[1] = data;
            break;
        case 7u:
            count = menu_objects.count;
            data = object->delay[0];
            entry->phase[0] = 0;
            entry->phase[1] = 0;
            menu_objects.count = count + 1;
            entry->pos[1] = 0x4000;
            entry->pos[0] = 0x4000;
            entry->delay = data;
            break;
        default:
            break;
    }
    /* Original A0240 applies the signed descriptor flags to the emitted entry */
    menu_object_apply_flags((sint32)(sint16)object->flags, entry);
}

static uint32 pres_signed_half(uint32 value)
{
    return (uint32)((sint32)(value + (value >> 31)) >> 1);
}

static uint32 pres_interpolate(uint32 current, uint32 previous, uint32 factor)
{
    uint32 product = factor * (previous - current);
    if ((sint32)product < 0)
        product += 4095;
    return previous - ((sint32)product >> 12);
}

static uint32 pres_menu_buttons(void)
{
    return pad_inputs[menu_fonts.context.active_pad].pressed;
}

static MENU_OBJECT_DESC *pres_cursor_object(uint32 base, uint32 index)
{
    return menu_objects.node[base + index].desc;
}

static void menu_cursor_update(void)
{
    FUNCTION_MARKER(0x8009B5F8, "PRES.BIN");
    uint32 base = menu_nav.cursor_first, index, old;
    MENU_OBJECT_DESC *object;
    MENU_OBJECT *current, *previous;
    uint32 current_x, previous_x, current_flags, previous_flags, half, factor;
    uint32 left_current, left_previous, right_current, right_previous, position;
    if (menu_objects.node[base].phase[0] == 4096 && menu_objects.node[base].phase[1] == 4096 && !menu_flow.transition_ticks && menu_session.input_enabled && menu_flow.paint_mode == PAINT_NAVIGATION && menu_flow.scr != 22 && pres_menu_buttons())
    {
        old = menu_nav.sel;
        menu_nav.prev = old;
        if (menu_flow.scr != 17 && menu_flow.scr != 23)
        {
            if (pres_menu_buttons() & 0x40)
            {
                if (old == menu_nav.count - 1)
                    menu_nav.sel = 0;
                else
                    menu_nav.sel = old + 1;
                audio_play_menu_sound(0);
            }
            if (pres_menu_buttons() & 0x10)
            {
                position = menu_nav.sel;
                if (!position)
                    position = menu_nav.count;
                menu_nav.sel = position - 1;
                audio_play_menu_sound(0);
            }
        }
        else if (menu_flow.scr == 23)
        {
            uint32 b = pres_menu_buttons(), row = old / 10, column = old % 10;
            if (b & 0x50)
                row = (row + (b & 16 ? 3 : 1)) % 4;
            if (b & 0xa0)
                column = (column + (b & 128 ? 9 : 1)) % 10;
            menu_nav.sel = row * 10 + column;
            if (menu_nav.sel != old)
                audio_play_menu_sound(0);
        }
        else
        {
            if (pres_menu_buttons() & 0x40)
            {
                menu_nav.sel = old + 10;
                audio_play_menu_sound(0);
            }
            if (pres_menu_buttons() & 0x10)
            {
                menu_nav.sel -= 10;
                audio_play_menu_sound(0);
            }
            if (pres_menu_buttons() & 0x80)
            {
                position = menu_nav.sel - 1;
                menu_nav.sel = position;
                if (position == 0xFFFFFFFF || position == 9 || position == 19)
                    menu_nav.sel = 29;
                audio_play_menu_sound(0);
            }
            if (pres_menu_buttons() & 0x20)
            {
                position = menu_nav.sel + 1;
                menu_nav.sel = position;
                if (position == 10)
                    menu_nav.sel = 0;
                else if (position == 20)
                    menu_nav.sel = 10;
                else if (position == 30)
                    menu_nav.sel = 20;
                audio_play_menu_sound(0);
            }
            position = menu_nav.sel;
            if ((sint32)position < 0)
                position += 30;
            else
                position %= 30;
            menu_nav.sel = position;
        }
        if (menu_nav.prev != menu_nav.sel)
        {
            base = menu_nav.cursor_first;
            for (index = 0; index < 5; ++index)
            {
                object = pres_cursor_object(base, index);
                menu_objects.node[(base + index)].phase[1] = 0;
                object->start[1] = object->pos[1];
            }
        }
    }
    current = (menu_nav.object_ref[menu_nav.sel] ? menu_objects.node + menu_nav.object_ref[menu_nav.sel] - 1 : NULL);
    previous = (menu_nav.object_ref[menu_nav.prev] ? menu_objects.node + menu_nav.object_ref[menu_nav.prev] - 1 : NULL);
    if (menu_flow.scr == 17 || menu_flow.scr == 23)
    {
        current->size[0] = 15;
        previous->size[0] = 15;
    }
    current_x = current->desc->pos[0];
    previous_x = previous->desc->pos[0];
    half = pres_signed_half(current->size[0]);
    left_current = (current_x & 0xFFFF) - half - 16;
    left_previous = (previous_x & 0xFFFF) - pres_signed_half(previous->size[0]) - 16;
    current_flags = current_x & 0xFFFF0000;
    previous_flags = previous_x & 0xFFFF0000;
    if (current_flags & 0x10000)
        left_current -= half;
    else if (!current_flags)
        left_current += half;
    if (previous_flags == 0x10000)
        left_previous -= pres_signed_half(previous->size[0]);
    else if (!previous_flags)
        left_previous += pres_signed_half(previous->size[0]);
    base = menu_nav.cursor_first;
    position = pres_interpolate(left_current, left_previous, menu_objects.node[base].phase[1]);
    object = pres_cursor_object(base, 0);
    object->pos[0] = position | 0x10000;
    object = pres_cursor_object(base, 0);
    object->pos[1] = ((uint16)current->desc->pos[1]) - pres_signed_half(current->size[1]) + 17 | 0x20000;
    position = (uint16)pres_cursor_object(base, 0)->pos[0];
    pres_cursor_object(base, 2)->pos[0] = position;
    position = pres_cursor_object(base, 0)->pos[1];
    pres_cursor_object(base, 2)->pos[1] = position;
    if (menu_flow.scr != 17 && menu_flow.scr != 23)
        position = ((uint16)current->desc->pos[0]) - pres_cursor_object(base, 2)->pos[0] + 1;
    else
        position = 24;
    menu_objects.node[(base + 2)].size[0] = position;
    half = pres_signed_half(current->size[0]);
    right_current = ((uint16)current->desc->pos[0]) + half + 12;
    right_previous = ((uint16)previous->desc->pos[0]) + pres_signed_half(previous->size[0]) + 12;
    if (current_flags & 0x10000)
        right_current -= half;
    else if (!current_flags)
        right_current += half;
    if (previous_flags == 0x10000)
        right_previous -= pres_signed_half(previous->size[0]);
    else if (!previous_flags)
        right_previous += pres_signed_half(previous->size[0]);
    base = menu_nav.cursor_first;
    factor = menu_objects.node[base].phase[1];
    pres_cursor_object(base, 3)->pos[0] = pres_interpolate(right_current, right_previous, factor);
    position = pres_cursor_object(base, 0)->pos[1];
    pres_cursor_object(base, 3)->pos[1] = position;
    position = (uint16)current->desc->pos[0];
    if (menu_flow.scr != 17 && menu_flow.scr != 23)
    {
        pres_cursor_object(base, 1)->pos[0] = position;
        position = pres_cursor_object(base, 3)->pos[0] - pres_cursor_object(base, 1)->pos[0] + 1;
    }
    else
    {
        pres_cursor_object(base, 1)->pos[0] = pres_cursor_object(base, 2)->pos[0] + 23;
        position = 20;
    }
    menu_objects.node[(base + 1)].size[0] = position;
    base = menu_nav.cursor_first;
    position = pres_cursor_object(base, 0)->pos[1];
    pres_cursor_object(base, 1)->pos[1] = position;
    position = (uint16)pres_cursor_object(base, 0)->pos[0];
    pres_cursor_object(base, 4)->pos[0] = position;
    position = ((uint16)pres_cursor_object(base, 0)->pos[1]) - 12;
    pres_cursor_object(base, 4)->pos[1] = position;
    position = pres_cursor_object(base, 4)->pos[0] - 12;
    position = ((uint16)pres_cursor_object(base, 3)->pos[0]) - position;
    menu_objects.node[(base + 4)].size[0] = position;
    for (index = 0; index < 5; ++index)
    {
        object = pres_cursor_object(base, index);
        object->end[0] = object->pos[0];
        object = pres_cursor_object(base, index);
        object->end[1] = object->pos[1];
    }
}

static uint32 pres_scale_reciprocal(uint32 value)
{
    XASSERT(value);
    return (uint32)(1048576 / (sint32)value);
}

void menu_begin_exit(void)
{
    FUNCTION_MARKER(0x8009CD44, "PRES.BIN");
    uint32 count = menu_objects.count, index, left, right, candidate;
    const MENU_CURVE *curve;
    MENU_OBJECT *entry;
    MENU_OBJECT_DESC *object;
    menu_flow.transition_ticks = 0;
    for (index = 0; (sint32)index < (sint32)count; ++index)
    {
        entry = menu_objects.node + index;
        entry->phase[0] = 0;
        entry->phase[1] = 0;
        entry->delay = entry->desc->delay[1];
        object = entry->desc;
        if (object->pos[0] & 0xFF000000)
            continue;
        if (object->pos[1] & 0xFF000000)
            continue;
        curve = object->curve[1];
        left = pres_scale_reciprocal(curve->rate[0]);
        right = pres_scale_reciprocal(curve->rate[1]);
        if ((sint32)left < (sint32)right)
            left = right;
        candidate = ((object->delay[1] + 2) << 8) + left;
        if ((sint32)menu_flow.transition_ticks < (sint32)candidate)
            menu_flow.transition_ticks = candidate;
    }
}

static void menu_options_cycle(MENU_LABEL_ID selected)
{
    FUNCTION_MARKER(0x8009C120, "PRES.BIN");
    uint32 buttons = pres_menu_buttons();
    uint32 direction = (buttons & 0x20) ? 1 : ((buttons & 0x80) ? 0xFFFFFFFF : 0);
    uint32 index, value;
    for (index = 0; (sint32)index < (sint32)menu_option_count; ++index)
    {
        const MENU_OPTION *option = menu_options[index];
        if (option->control_id != selected)
            continue;
        value = *option->value;
        if (direction == 0xFFFFFFFF && (sint32)option->minimum >= (sint32)value)
            continue;
        if (direction == 1 && (sint32)value >= (sint32)option->maximum)
            continue;
        *option->value = value + direction;
        menu_option_refresh(option);
    }
}

void menu_update(uint32 menu)
{
    FUNCTION_MARKER(0x800A0080, "PRES.BIN");
    MENU_LABEL_ID object = LABEL_NONE;
#if USE_NET
    if (online_transition_step())
    {
        menu_animate_objects();
        return;
    }
    if (menu == 22 || menu == 23)
    {
        online_menu();
        menu_animate_objects();
        return;
    }
#endif
    if (menu_flow.next_scr != 0xFFFFFFFF || menu_flow.action == 7)
    {
        if (!menu_flow.anim_phase && !menu_flow.transition_ticks)
        {
            uint32 index, selection;
            menu_begin_exit();
            index = menu_flow.scr;
            selection = menu_nav.sel;
            menu_flow.anim_phase = 1;
            menu_last_sel[index] = (uint8)selection;
        }
        else if (menu_flow.anim_phase == 1 && !menu_flow.transition_ticks)
            menu_advance();
    }
    else if (!menu_flow.transition_ticks)
    {
        if ((sint32)menu_option_count > 0)
        {
            menu_options_cycle(menu_objects.node[menu_nav.object_ref[menu_nav.sel] - 1].desc->content.label);
        }
        if (menu_nav.count)
        {
            object = menu_objects.node[menu_nav.object_ref[menu_nav.sel] - 1].desc->content.label;
        }
        if (menu_screens[menu].input)
            menu_screens[menu].input(object);
    }
    menu_animate_objects();
    if (online_selecting())
        online_selection_step();
}

static uint32 pres_truncate_fixed(uint32 value)
{
    if ((sint32)value < 0)
        value += 4095;
    return (uint32)((sint32)value >> 12);
}

static void pres_color_pulse(MENU_OBJECT *entry, sint32 both_channels)
{
    uint32 timer = entry->pulse_ticks - 1;
    uint32 level, amplitude;
    entry->pulse_ticks = (uint16)timer;
    if ((sint16)timer != -1)
        return;
    level = (sint32)(sint16)entry->pulse;
    entry->pulse_ticks = 0;
    if ((sint32)level > 0)
    {
        entry->pulse = (uint16)(level + 256);
        if ((sint16)entry->pulse > 4096)
            entry->pulse = 4096;
        amplitude = (sint32)(sint16)entry->pulse;
    }
    else if ((sint32)level < 0)
    {
        entry->pulse = (uint16)(level - 256);
        if ((sint16)entry->pulse < -4096)
            entry->pulse = (uint16)-4096;
        amplitude = ((sint16)entry->pulse) + 4096u;
    }
    else
        amplitude = 0;
    if (both_channels)
    {
        entry->color[0] = (uint8)pres_truncate_fixed(amplitude * 96);
        entry->color[1] = (uint8)(pres_truncate_fixed(amplitude * 207) + 48);
    }
    else
        entry->color[0] = (uint8)(pres_truncate_fixed(amplitude * 207) + 48);
}

static void menu_object_tick(MENU_OBJECT *entry)
{
    FUNCTION_MARKER(0x800A03CC, "PRES.BIN");
    uint32 flags = entry->blink, countdown = flags & 0x7FFF;
    if (countdown)
    {
        uint32 preserved = flags & 0xFFFF8000;
        --countdown;
        if (!countdown)
            flags = preserved ^ 0xFFFF8000 | 24;
        else
            flags = countdown | preserved;
        entry->blink = (uint16)flags;
    }
    if (entry->desc->flags & 1024)
        pres_color_pulse(entry, 1);
    if (entry->desc->flags & 2048)
        pres_color_pulse(entry, 0);
}

static uint32 pres_position_alignment(uint32 encoded, uint32 extent)
{
    uint32 position = (sint32)(sint16)encoded;
    if (encoded & 0x10000)
        return position - extent + 1;
    if (encoded & 0x20000)
        return position - pres_signed_half(extent);
    return position;
}

static uint32 pres_spline_position(MENU_OBJECT *entry, const MENU_CURVE *curve, uint32 source, uint32 target, uint32 axis)
{
    uint32 phase = entry->phase[axis];
    uint32 square = pres_truncate_fixed(phase * phase);
    uint32 cubic = pres_truncate_fixed(square * phase);
    const uint32 *tangent = axis ? curve->y : curve->x;
    uint32 first = tangent[0], second = tangent[1];
    uint32 spline = ((square * 3 - cubic * 2) << 12) + (cubic - square * 2 + phase) * first + (cubic - square) * second;
    uint32 start = pres_position_alignment(source, entry->size[axis]);
    uint32 end = pres_position_alignment(target, entry->size[axis]);
    float t = phase / 4096.f;
    float weight = t * t * (3.f - 2.f * t) + t * (1.f - t) * ((1.f - t) * (sint32)first - t * (sint32)second) / 4096.f;
    hd_menu_position((uint32)(entry - menu_objects.node), axis, (sint32)start + (sint32)(end - start) * weight);
    return start + pres_truncate_fixed((end - start) * pres_truncate_fixed(spline));
}

static void menu_animate_objects(void)
{
    FUNCTION_MARKER(0x8009CEA8, "PRES.BIN");
    MENU_OBJECT *entry, *linked;
    MENU_OBJECT_DESC *object;
    const MENU_CURVE *curve;
    uint32 index, mode, source_x = 0, source_y = 0, target_x = 0, target_y = 0;
    uint32 encoded, position, timer, phase;
    if (!menu_objects.count)
        return;
    if (menu_nav.count)
        menu_cursor_update();
    timer = menu_flow.transition_ticks - 256;
    menu_flow.transition_ticks = timer;
    if ((sint32)timer < 0)
        menu_flow.transition_ticks = 0;
    for (index = 0; (sint32)index < (sint32)menu_objects.count; ++index)
    {
        entry = menu_objects.node + index;
        menu_object_tick(entry);
        mode = menu_flow.anim_phase;
        object = entry->desc;
        if (!mode)
        {
            curve = object->curve[0];
            source_x = object->start[0];
            source_y = object->start[1];
            target_x = object->pos[0];
            target_y = object->pos[1];
        }
        else if (mode == 1)
        {
            curve = object->curve[1];
            source_x = object->pos[0];
            source_y = object->pos[1];
            target_x = object->end[0];
            target_y = object->end[1];
        }
        else
        {
            /* Original carries uninitialized incoming S2 through S6 for unsupported phases */
            XASSERT(mode <= 1);
            continue;
        }
        /* Preserve first-object count, Y and GPU header observations */
        encoded = entry->desc->pos[0];
        if (encoded & 0x40000000)
        {
            position = (index == 0 ? menu_objects.count : menu_objects.node[index - 1].pos[0]) + (index == 0 ? menu_wave.tail[1][0] : menu_objects.node[index - 1].size[0]) - 1;
            entry->pos[0] = position;
            position += (uint32)(sint16)entry->desc->pos[0];
            entry->pos[0] = position;
        }
        else if (encoded & 0x20000000)
        {
            position = (index == 0 ? menu_objects.count : menu_objects.node[index - 1].pos[0]) - entry->size[0] + 1;
            entry->pos[0] = position;
            entry->pos[0] = position + ((sint16)entry->desc->pos[0]);
        }
        else if ((sint32)encoded < 0)
        {
            position = (index == 0 ? menu_objects.count : menu_objects.node[index - 1].pos[0]);
            entry->pos[0] = position;
            entry->pos[0] = position + ((sint16)entry->desc->pos[0]);
        }
        else
        {
            linked = entry->parent;
            if (!linked)
                entry->pos[0] = pres_spline_position(entry, curve, source_x, target_x, 0);
            else
            {
                position = (sint32)(sint16)(linked->pos[0] + encoded);
                entry->pos[0] = position;
                encoded = entry->desc->pos[0];
                if (encoded & 0x10000)
                    entry->pos[0] = position - 1 - entry->size[0];
                else if (encoded & 0x20000)
                    entry->pos[0] = position - pres_signed_half(entry->size[0]);
            }
        }
        encoded = entry->desc->pos[1];
        if (encoded & 0x20000000)
        {
            position = (index == 0 ? menu_objects.header_y : menu_objects.node[index - 1].pos[1]) - entry->size[1] + 1;
            entry->pos[1] = position;
            entry->pos[1] = position + ((sint16)entry->desc->pos[1]);
        }
        else if (encoded & 0x40000000)
        {
            position = (index == 0 ? menu_objects.header_y : menu_objects.node[index - 1].pos[1]) + (index == 0 ? menu_wave.tail[1][1] : menu_objects.node[index - 1].size[1]) - 1;
            entry->pos[1] = position;
            entry->pos[1] = position + ((sint16)entry->desc->pos[1]);
        }
        else if ((sint32)encoded < 0)
        {
            position = (index == 0 ? menu_objects.header_y : menu_objects.node[index - 1].pos[1]);
            entry->pos[1] = position;
            entry->pos[1] = position + ((sint16)entry->desc->pos[1]);
        }
        else
        {
            linked = entry->parent;
            if (!linked)
                entry->pos[1] = pres_spline_position(entry, curve, source_y, target_y, 1);
            else
            {
                position = (sint32)(sint16)(linked->pos[1] + encoded);
                entry->pos[1] = position;
                encoded = entry->desc->pos[1];
                if (encoded & 0x10000)
                    entry->pos[1] = position - 1 - entry->size[1];
                else if (encoded & 0x20000)
                    entry->pos[1] = position - pres_signed_half(entry->size[1]);
            }
        }
        timer = entry->delay - 1;
        entry->delay = timer;
        if ((sint32)timer < 0)
        {
            entry->delay = 0;
            phase = entry->phase[0] + curve->rate[0];
            entry->phase[0] = phase;
            if ((sint32)phase > 4096)
                entry->phase[0] = 4096;
            phase = entry->phase[1] + curve->rate[1];
            entry->phase[1] = phase;
            if ((sint32)phase > 4096)
                entry->phase[1] = 4096;
        }
    }
}

static void pres_render_model(MENU_OBJECT *entry)
{
    MATRIX matrix = {0};
    sint32 camera[3], target[3];
    const MENU_PREVIEW *preview = entry->desc->content.preview;
    uint32 index;
    MODEL_MESH model = vehicle_models[0].current;
    MODEL_HEADER *header = (MODEL_HEADER *)model.data;
    matrix.m[0][0] = matrix.m[1][1] = matrix.m[2][2] = 4096;
    header->pos.x = entry->pos[0] << 8;
    header->pos.y = entry->pos[1] << 8;
    header->pos.z = entry->pos[2] << 8;
    vehicle_position[0].x = header->pos.x;
    vehicle_position[0].y = header->pos.y;
    vehicle_position[0].z = header->pos.z;
    target[0] = 0;
    target[1] = header->pos.y;
    target[2] = header->pos.z;
    memcpy(camera, preview->camera.component, sizeof(camera));
    camera_set_pos(camera);
    camera_look_at(target, 2048);
    for (index = 0; index < 3; ++index)
    {
        entry->angle.bits[index] = (uint16)(entry->angle.bits[index] + preview->spin.bits[index]);
    }
    rotation_matrix_from_angles((sint16 *)matrix.m, (const sint16 *)entry->angle.bits);
    memcpy(&vehicle_orientation[0].transform, &matrix, sizeof(matrix));
    light_set_ambient(preview->ambient[0], preview->ambient[1], preview->ambient[2]);
    light_set_vector(0, preview->direction.component, preview->light[0], preview->light[1], preview->light[2]);
    light_set_vector(1, preview->direction.component, 0, 0, 0);
    light_set_vector(2, preview->direction.component, 0, 0, 0);
    light_apply_object(&matrix);
    geometry_set_object_view(&matrix, &header->pos);
    if (menu_flow.scr == 4 || menu_flow.scr == 9 || menu_flow.scr == 16)
    {
        menu_model_draw_envmap(model);
        model_draw(model);
        hd_preview_wheels();
        vehicle_draw_wheels(0);
    }
    else
        model_draw(model);
}

void menu_objects_draw(void)
{
    FUNCTION_MARKER(0x8009DA08, "PRES.BIN");
    uint32 x = game_settings.scr_x, y = game_settings.scr_y, count = menu_objects.count;
    MENU_OBJECT *entry;
    MENU_OBJECT_DESC *object;
    uint32 index, type, component, base, height, row, channel;
    uint32 value, product, source, color[3], style;
    PSX_RECT rectangle;
    frame_state.buffers[0].display.screen.x = (uint16)x;
    frame_state.buffers[1].display.screen.x = (uint16)x;
    frame_state.buffers[0].display.screen.y = (uint16)y;
    frame_state.buffers[1].display.screen.y = (uint16)y;
    if ((sint32)count <= 0)
        return;
    for (index = 0; (sint32)index < (sint32)menu_objects.count; ++index)
    {
        entry = menu_objects.node + index;
#if USE_NET
        // replace the entire footer behind the chat prompt
        if (menu_flow.scr == 22 && index == footer_index && online_chat_draw((sint32)entry->pos[0]))
        {
            while (index + 1 < count && menu_objects.node[index + 1].parent == entry)
            {
                ++index;
            }
            continue;
        }
#endif
        if (entry->blink & 0x8000 && index != menu_nav.cursor_first + 4)
            continue;
        x = entry->pos[0];
        if ((sint32)(x + entry->size[0]) < 0 || (sint32)x >= 513)
            continue;
        y = entry->pos[1];
        if ((sint32)(y + entry->size[1]) < 0 || (sint32)y >= 241)
            continue;
        if (index == menu_nav.cursor_first || index == menu_nav.cursor_first + 1 || index == menu_nav.cursor_first + 2 || index == menu_nav.cursor_first + 3 || index == menu_nav.cursor_first + 4)
            if (!menu_objects.cursor_visible || ((menu_flow.scr >= 21 || online_selecting()) && (menu_flow.transition_ticks || menu_flow.anim_phase)))
                continue;
        object = entry->desc;
        type = (sint32)(sint16)object->type;
        switch (type)
        {
            case 0u:
            {
                MENU_LABEL_ID id = object->content.label;
                const MENU_LABEL *label = &menu_labels[id];
                if (menu_flow.scr == 0 && (id == LABEL_CARD_MISSING || id == LABEL_SAVE_UNAVAILABLE))
                    break;
                XASSERT(!((label->font & 0x7F) >= 3));
                y = entry->pos[1] + menu_fonts.row[label->font & 0x7F].baseline;
                if ((menu_flow.scr != 22 || menu_objects.cursor_visible) && menu_nav.object_ref[menu_nav.sel] == index + 1 && menu_objects.node[menu_nav.cursor_first].phase[1] == 4096 && (sint16)entry->disabled == 0)
                    style = 1;
                else if ((sint16)entry->disabled == 1)
                    style = 7;
                else
                    style = label->style;
                menu_font_set_color(style);
                uint32 first = menu_font.index;
                menu_text_draw(label->font, (sint32)entry->pos[0], (sint32)y, label->text[game_selection.language]);
                hd_menu_packets(index, menu_font_pool + first, (menu_font.index - first) * sizeof(POLY_GT4));
                break;
            }
            case 1u:
            {
                POLY_FT4 *packet;
                y = entry->pos[1];
                packet = entry->packet.sprite + frame_state.buffer_index;
                hd_menu_packets(index, packet, sizeof(*packet));
                setXY4(packet, entry->pos[0], y, entry->pos[0] - 1u + entry->size[0], y, entry->pos[0], y - 1u + entry->size[1], entry->pos[0] - 1u + entry->size[0], y - 1u + entry->size[1]);
                setRGB0(packet, entry->color[0], entry->color[1], entry->color[2]);
                AddPrim(frame_state.current->ot + ((entry->desc->flags & 0x2000) ? 256 : 0), packet);
                break;
            }
            case 2u:
                pres_render_model(entry);
                break;
            case 3u:
            {
                POLY_GT4 *packet;
                y = entry->pos[1];
                height = entry->size[1];
                packet = entry->packet.gradient + frame_state.buffer_index;
                hd_menu_packets(index, packet, sizeof(*packet));
                for (row = 0; row < 4; ++row)
                {
                    packet->p[row].rgbc.r = object->content.gradient.rgb[row][0];
                    packet->p[row].rgbc.g = object->content.gradient.rgb[row][1];
                    packet->p[row].rgbc.b = object->content.gradient.rgb[row][2];
                }
                setXY0(packet, entry->pos[0], y);
                packet->p[1].xy.x = (sint16)(entry->pos[0] + entry->size[0] + object->content.gradient.top_offset);
                packet->p[1].xy.y = (sint16)y;
                packet->p[2].xy.x = (sint16)(entry->pos[0] + object->content.gradient.bottom_offset);
                packet->p[2].xy.y = (sint16)(y + height);
                packet->p[3].xy.x = (sint16)(entry->pos[0] + entry->size[0]);
                packet->p[3].xy.y = (sint16)(y + height);
                AddPrim(frame_state.current->ot, packet);
                break;
            }
            case 4u:
                /* Compound objects are expanded during construction and have no render case */
                break;
            case 5u:
                rectangle.w = object->content.image.width;
                rectangle.x = (sint16)entry->pos[0];
                rectangle.h = object->content.image.height;
                base = frame_state.buffer_index << 8;
                rectangle.y = (sint16)(base + entry->pos[1]);
                source = object->content.image.offset + (uint32)sizeof(paint_palette_tim.header);
                value = rectangle.y + rectangle.h;
                if ((sint32)value < (sint32)base || rectangle.y >= (sint32)(base + 240))
                    break;
                if ((sint32)value >= (sint32)(base + 240))
                    rectangle.h = (sint16)(base + 240 - rectangle.y);
                else if (rectangle.y < (sint32)base)
                {
                    rectangle.h = (sint16)((uint32)rectangle.y + (uint32)rectangle.h - base);
                    rectangle.y = (sint16)base;
                    source += (object->content.image.height - (uint32)rectangle.h) << 9;
                }
                {
                    sint32 loaded = source <= sizeof(paint_palette_tim) && gpu_load_image_span(&rectangle, (const uint8 *)&paint_palette_tim + source, sizeof(paint_palette_tim) - source) >= 0;
                    XASSERT(loaded);
                }
                break;
            case 6u:
            {
                if (menu_objects.node[menu_nav.cursor_first].phase[0] != 4096 && menu_objects.node[menu_nav.cursor_first].phase[1] != 4096)
                    break;
                paint_draw_sliders();
                height = entry->size[1];
                y = entry->pos[1];
                for (row = 0; (sint32)row < (sint32)height; ++row)
                {
                    XASSERT(row < 128);
                    LINE_G2 *paint_packet = &paint_packets.strip[row * 2 + frame_state.buffer_index];
                    for (channel = 0; channel < 2; ++channel)
                    {
                        for (component = 0; component < 3; ++component)
                        {
                            source = paint_gradient.start[channel][component];
                            product = (paint_gradient.end[channel][component] - source) * row;
                            color[component] = source + (sint32)product / (sint32)height;
                        }
                        paint_packet->p[channel].rgbc.r = (uint8)color[0];
                        paint_packet->p[channel].rgbc.g = (uint8)color[1];
                        paint_packet->p[channel].rgbc.b = (uint8)color[2];
                    }
                    paint_packet->p[0].xy.x = (sint16)entry->pos[0];
                    paint_packet->p[0].xy.y = (sint16)(y + row);
                    paint_packet->p[1].xy.y = (sint16)(y + row);
                    paint_packet->p[1].xy.x = (sint16)(entry->pos[0] + entry->size[0]);
                    AddPrim(frame_state.current->ot, paint_packet);
                }
                break;
            }
            case 7u:
                /* Original 94604 draws the background at 256,120 */
                menu_wave_draw(256, 120);
                break;
            default:
                break;
        }
    }
}
