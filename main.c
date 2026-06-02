
#include <kernel.h>
#include <sifrpc.h>
#include <stdlib.h>
#include <gsKit.h>
#include <dmaKit.h>
#include <libpad.h>
 
static char padBuf[256] __attribute__((aligned(64)));
 
static void initPad(void) {
    padInit(0);
    padPortOpen(0, 0, padBuf);
}
 
static int padReady(void) {
    int state = padGetState(0, 0);
    return (state == PAD_STATE_STABLE || state == PAD_STATE_FINDCTP1);
}
 
int main(void) {
    SifInitRpc(0);
 
    GSGLOBAL *gsGlobal = gsKit_init_global();
    gsGlobal->Mode            = GS_MODE_NTSC;
    gsGlobal->Width           = 640;
    gsGlobal->Height          = 448;
    gsGlobal->PSM             = GS_PSM_CT32;
    gsGlobal->PSMZ            = GS_PSMZ_16;
    gsGlobal->ZBuffering      = GS_SETTING_OFF;
    gsGlobal->DoubleBuffering = GS_SETTING_ON;
    gsGlobal->PrimAlphaEnable = GS_SETTING_OFF;
 
    dmaKit_init(D_CTRL_RELE_OFF, D_CTRL_MFD_OFF, D_CTRL_STS_UNSPEC,
                D_CTRL_STD_OFF, D_CTRL_RCYC_8, 1 << DMA_CHANNEL_GIF);
    dmaKit_chan_init(DMA_CHANNEL_GIF);
 
    gsKit_init_screen(gsGlobal);
    gsKit_mode_switch(gsGlobal, GS_ONESHOT);
 
    initPad();
    while (!padReady()) { }
 
    u64 colorBg  = GS_SETREG_RGBAQ(0x10, 0x10, 0x40, 0x00, 0x00);
    u64 colorCar = GS_SETREG_RGBAQ(0xFF, 0x20, 0x20, 0x00, 0x00);
    u64 colorGnd = GS_SETREG_RGBAQ(0x20, 0x80, 0x20, 0x00, 0x00);
 
    int frame = 0;
 
    while (1) {
        frame++;
 
        struct padButtonStatus btn;
        padRead(0, 0, &btn);
        u32 btns = ~btn.btns;
 
        // Patrat care bounceaza stanga-dreapta
        float px = 320.0f + 200.0f * (float)((frame % 120) - 60) / 60.0f;
 
        // Fond pulseaza albastru/rosu ca sa stim ca loop-ul traieste
        u64 bg = ((frame / 30) % 2 == 0) ? colorBg :
                  GS_SETREG_RGBAQ(0x80, 0x00, 0x00, 0x00, 0x00);
 
        gsKit_clear(gsGlobal, bg);
 
        // Teren verde
        gsKit_prim_sprite(gsGlobal,
            0,   380,
            640, 448,
            1, colorGnd);
 
        // Patrat galben care bounceaza
        gsKit_prim_sprite(gsGlobal,
            px - 30, 200,
            px + 30, 260,
            1, colorCar);
 
        gsKit_queue_exec(gsGlobal);
        gsKit_sync_flip(gsGlobal);
    }
 
    return 0;
}
 
