/* Page snd: the original's tunes on the first AY, its effects on the second. */
#ifndef SND_H
#define SND_H
void snd_setup(void);
void snd_frame(void);           /* 50 times a second, from the interrupt. MMU6 has this page, MMU7 the original's sound */
#endif
