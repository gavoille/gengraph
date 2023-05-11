#include "color.h"


graph_color_props COLOR = {
  .COLOR_CHAR = "redjykugfocatbhsqvmpinzxlw",
  .COLOR_RGB = { /* palette des couleurs de base, l'ordre doit être celui de COLOR_CHAR */
                   // Noms HTML
    {255,  0,  0}, // r=red
    {210,105, 30}, // e=chocolate
    {255,140,  0}, // d=darkorange
    {255,165,  0}, // j=orange
    {255,255,  0}, // y=yellow
    {240,230,140}, // k=khaki
    {154,205, 50}, // u=yellowgreen
    {  0,255,  0}, // g (green)=lime
    { 34,139, 34}, // f=forestgreen
    {128,128,  0}, // o=olive
    {  0,255,255}, // c=cyan
    {127,255,212}, // a=aquamarine
    {  0,128,128}, // t=teal
    {  0,  0,255}, // b=blue
    {255,105,180}, // h=hotpink
    {250,128,114}, // s=salmon
    {255,192,203}, // q=pink
    {238,130,238}, // v=violet
    {255,  0,255}, // m=magenta
    {128,  0,128}, // p=purple
    { 75,  0,130}, // i=indigo
    {  0,  0,128}, // n=navy
    {  0,  0,  0}, // z=black
    {128,128,128}, // x=gray
    {230,230,250}, // l=lavender
    {255,255,255}  // w=white
  },
  .COLOR_NB = ARRAY_SIZE(COLOR.COLOR_RGB),
  .PALETTE = COLOR.COLOR_RGB,
  .NPAL = ARRAY_SIZE(COLOR.COLOR_RGB),
};
