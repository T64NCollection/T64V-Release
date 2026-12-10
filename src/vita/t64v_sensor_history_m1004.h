#ifndef T64V_SENSOR_HISTORY_M1004_H
#define T64V_SENSOR_HISTORY_M1004_H
#include <stddef.h>
#include <stdint.h>
#include "../../romloader/t64v_board_buffers_internal.h"

/* Decode the already authenticated original Sensor Check backdrop
 * (320x240 CI8 plus RGBA5551 palette) to Vita RGBA bytes. No game bytes
 * are embedded. Caller retains row padding; invalid inputs write nothing. */
static inline int t64v_sensor_history_decode_m1004(const uint8_t *source,size_t source_size,
    uint8_t *destination,size_t stride,size_t capacity)
{
    enum {WIDTH=320, HEIGHT=240, IMAGE_BYTES=76800, SOURCE_BYTES=77312};
    if(!source||!destination||source_size<SOURCE_BYTES||stride<WIDTH*4U||
       (stride&3U)||stride>SIZE_MAX/HEIGHT||capacity<stride*HEIGHT)return -1;
    const T64VBoardBuffer regions[]={{source,SOURCE_BYTES},{destination,stride*HEIGHT}};
    if(!t64v_board_buffers_disjoint(regions,2))return -1;
    uint8_t colors[256][4];
    for(unsigned i=0;i<256;i++){
        unsigned v=((unsigned)source[IMAGE_BYTES+2U*i]<<8)|source[IMAGE_BYTES+2U*i+1U];
        unsigned r=(v>>11)&31U,g=(v>>6)&31U,b=(v>>1)&31U;
        colors[i][0]=(uint8_t)((r<<3)|(r>>2));
        colors[i][1]=(uint8_t)((g<<3)|(g>>2));
        colors[i][2]=(uint8_t)((b<<3)|(b>>2));
        colors[i][3]=(uint8_t)((v&1U)?255U:0U);
    }
    for(unsigned y=0;y<HEIGHT;y++){
        uint8_t *d=destination+stride*y;
        const uint8_t *s=source+WIDTH*y;
        for(unsigned x=0;x<WIDTH;x++){
            const uint8_t *c=colors[s[x]];
            d[4U*x]=c[0];d[4U*x+1]=c[1];d[4U*x+2]=c[2];d[4U*x+3]=c[3];
        }
    }
    return 0;
}

/* The original backdrop includes a one-pixel, four-column Sensor Check
 * grid. The history page does not use it. Fill only those pixels from
 * immediate neighbors, leaving the head, clip and texture elsewhere intact. */
static inline int t64v_sensor_history_remove_grid_m1005(
    uint8_t *destination,size_t stride,size_t capacity)
{
    enum {WIDTH=320, HEIGHT=240};
    if(!destination||stride<WIDTH*4U||(stride&3U)||
       stride>SIZE_MAX/HEIGHT||capacity<stride*HEIGHT)return -1;
    static const unsigned columns[]={21U,90U,159U,228U,297U};
    static const unsigned rows[]={118U,219U};
    for(unsigned y=119U;y<219U;y++)
        for(unsigned k=0;k<sizeof columns/sizeof *columns;k++){
            size_t i=stride*y+4U*columns[k];
            for(unsigned c=0;c<4U;c++)
                destination[i+c]=(uint8_t)(((unsigned)destination[i-4U+c]+
                    destination[i+4U+c]+1U)/2U);
        }
    for(unsigned k=0;k<sizeof rows/sizeof *rows;k++)
        for(unsigned x=21U;x<=297U;x++){
            size_t i=stride*rows[k]+4U*x;
            for(unsigned c=0;c<4U;c++)
                destination[i+c]=(uint8_t)(((unsigned)destination[i-stride+c]+
                    destination[i+stride+c]+1U)/2U);
        }
    return 0;
}
#endif
