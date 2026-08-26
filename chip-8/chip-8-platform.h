#include <stdint.h>
void quit_platform();
void init_platform();
void poll_platform(uint8_t keyboard[16], uint32_t video_buffer[64][32], double frame_time);