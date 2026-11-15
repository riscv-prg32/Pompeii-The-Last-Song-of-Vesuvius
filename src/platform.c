#include "platform.h"
#include "game.h"
void arelia_run_frame(AreliaHost *host, void *state, uint8_t *framebuffer){
 AreliaGame *game = (AreliaGame *)state;
 if(!host || !game || !framebuffer) return;
 game_step(game, host->read_buttons ? host->read_buttons(host->ctx) : 0u);
 game_render(game, framebuffer);
 game_palette(game, host->palette);
 if(host->present_indexed) host->present_indexed(host->ctx, framebuffer, host->palette, ARELIA_RW, ARELIA_RH);
 arelia_audio_frame(&host->audio, game, host->play_note, host->ctx);
 game->sound_event = 0;
 if(host->wait_frame) host->wait_frame(host->ctx);
}
