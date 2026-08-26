#include <stdint.h>
void quit_platform();
void init_platform();
int poll_platform(uint8_t keyboard[16], uint32_t video_buffer[64][32], unsigned frame_time);