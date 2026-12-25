/* Video do PS4 via Piglet/EGL (mesmo caminho do sample "piglet" do OpenOrbis).
   Recebe o quadro ARGB 240x135 do nucleo e desenha em 1920x1080. */
#ifndef PS4_VIDEO_H
#define PS4_VIDEO_H
#include <stdint.h>
int  pv_init(void);                    /* 0 = ok; senao um codigo de erro (veja o log) */
void pv_present(const uint32_t *fb);   /* fb: KF_W*KF_H pixels ARGB8888 */
void pv_shutdown(void);
#endif
