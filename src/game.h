#ifndef GAME_H
#define GAME_H

#include "psx.h"
#include "xport.h"
#include "data.h"
#include "textures.h"
#include "settings.h"
#include "music.h"
#include "audio.h"
#include "vehicle.h"
#include "race_state.h"
#include "cheats.h"
#include "pause.h"
#include "hud.h"
#include "replay.h"
#include "frame.h"
#include "hd.h"
#include "online.h"
#include "packets.h"
#include "finish_skull.h"
#include "race_fade.h"
#include "flare.h"
#include "font_packets.h"
#include "font_metrics.h"
#include "menu_effects.h"
#include "menu.h"
#include "geometry.h"
#include "level.h"
#include "camera.h"
#include "vehicle_paint.h"
#include "player_names.h"
#include "save.h"
#include "controller.h"
#include "input.h"
#include "records.h"
#include "unlocks.h"

void startup(void);
void game_main_loop(void);

#endif
