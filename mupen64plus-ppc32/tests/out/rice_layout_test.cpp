#include <cstdio>
#include <cstring>
typedef unsigned char uint8; typedef unsigned char uchar; typedef signed char s8; typedef int s32; typedef unsigned int u32; typedef unsigned char u8;
typedef unsigned short uint16; typedef unsigned int uint32; typedef unsigned long long uint64;
typedef unsigned int COLOR; typedef struct { float u, v; } TexCord;
#include "RiceEndian.h"
typedef struct {
#ifdef RICE_BIG_ENDIAN
    /* big-endian host: members of each 32-bit word reversed */
    union {
        unsigned int w0;
        struct {
            unsigned int cmd:8;
            unsigned int arg0:24;
        };
    };
    unsigned int w1;
#else
    union {
        unsigned int w0;
        struct {
            unsigned int arg0:24;
            unsigned int cmd:8;
        };
    };
    unsigned int w1;
#endif
} Gwords;
typedef struct {
#ifdef RICE_BIG_ENDIAN
    /* big-endian host: members of each 32-bit word reversed */
    unsigned int w0;
    unsigned int flag:8;
    unsigned int v0:8;
    unsigned int v1:8;
    unsigned int v2:8;
#else
    unsigned int w0;
    unsigned int v2:8;
    unsigned int v1:8;
    unsigned int v0:8;
    unsigned int flag:8;
#endif
} GGBI0_Tri1;
typedef struct {
#ifdef RICE_BIG_ENDIAN
    /* big-endian host: members of each 32-bit word reversed */
    unsigned int cmd:8;
    unsigned int v2:8;
    unsigned int v1:8;
    unsigned int v0:8;
    unsigned int flag:8;
    unsigned int pad:24;
#else
    unsigned int v0:8;
    unsigned int v1:8;
    unsigned int v2:8;
    unsigned int cmd:8;
    unsigned int pad:24;
    unsigned int flag:8;
#endif
} GGBI2_Tri1;
typedef struct {
#ifdef RICE_BIG_ENDIAN
    /* big-endian host: members of each 32-bit word reversed */
    unsigned int cmd:8;
    unsigned int v5:7;
    unsigned int :1;
    unsigned int v4:7;
    unsigned int :1;
    unsigned int v3:7;
    unsigned int :1;
    unsigned int flag:8;
    unsigned int v2:7;
    unsigned int :1;
    unsigned int v1:7;
    unsigned int :1;
    unsigned int v0:7;
    unsigned int :1;
#else
    unsigned int :1;
    unsigned int v3:7;
    unsigned int :1;
    unsigned int v4:7;
    unsigned int :1;
    unsigned int v5:7;
    unsigned int cmd:8;
    unsigned int :1;
    unsigned int v0:7;
    unsigned int :1;
    unsigned int v1:7;
    unsigned int :1;
    unsigned int v2:7;
    unsigned int flag:8;
#endif
} GGBI2_Tri2;
typedef struct {
#ifdef RICE_BIG_ENDIAN
    /* big-endian host: members of each 32-bit word reversed */
    unsigned int w0;
    unsigned int v3:8;
    unsigned int v0:8;
    unsigned int v1:8;
    unsigned int v2:8;
#else
    unsigned int w0;
    unsigned int v2:8;
    unsigned int v1:8;
    unsigned int v0:8;
    unsigned int v3:8;
#endif
} GGBI0_Ln3DTri2;
typedef struct {
#ifdef RICE_BIG_ENDIAN
    /* big-endian host: members of each 32-bit word reversed */
    unsigned int cmd:8;
    unsigned int v3:8;
    unsigned int v4:8;
    unsigned int v5:8;
    unsigned int flag:8;
    unsigned int v0:8;
    unsigned int v1:8;
    unsigned int v2:8;
#else
    unsigned int v5:8;
    unsigned int v4:8;
    unsigned int v3:8;
    unsigned int cmd:8;

    unsigned int v2:8;
    unsigned int v1:8;
    unsigned int v0:8;
    unsigned int flag:8;
#endif
} GGBI1_Tri2;
typedef struct {
#ifdef RICE_BIG_ENDIAN
    /* big-endian host: members of each 32-bit word reversed */
    unsigned int cmd:8;
    unsigned int v5:8;
    unsigned int v4:8;
    unsigned int v3:8;
    unsigned int flag:8;
    unsigned int v2:8;
    unsigned int v1:8;
    unsigned int v0:8;
#else
    unsigned int v3:8;
    unsigned int v4:8;
    unsigned int v5:8;
    unsigned int cmd:8;

    unsigned int v0:8;
    unsigned int v1:8;
    unsigned int v2:8;
    unsigned int flag:8;
#endif
} GGBI2_Line3D;
typedef struct {
#ifdef RICE_BIG_ENDIAN
    /* big-endian host: members of each 32-bit word reversed */
    unsigned int cmd:8;
    unsigned int n:4;
    unsigned int v0:4;
    unsigned int len:16;
    unsigned int addr;
#else
    unsigned int len:16;
    unsigned int v0:4;
    unsigned int n:4;
    unsigned int cmd:8;
    unsigned int addr;
#endif
} GGBI0_Vtx;
typedef struct {
#ifdef RICE_BIG_ENDIAN
    /* big-endian host: members of each 32-bit word reversed */
    unsigned int cmd:8;
    unsigned int v0:7;
    unsigned int :1;
    unsigned int n:6;
    unsigned int len:10;
    unsigned int addr;
#else
    unsigned int len:10;
    unsigned int n:6;
    unsigned int :1;
    unsigned int v0:7;
    unsigned int cmd:8;
    unsigned int addr;
#endif
} GGBI1_Vtx;
typedef struct {
#ifdef RICE_BIG_ENDIAN
    /* big-endian host: members of each 32-bit word reversed */
    unsigned int cmd:8;
    unsigned int :4;
    unsigned int n:8;
    unsigned int :4;
    unsigned int vend:7;
    unsigned int :1;
    unsigned int addr;
#else
    unsigned int :1;
    unsigned int vend:7;
    unsigned int :4;
    unsigned int n:8;
    unsigned int :4;
    unsigned int cmd:8;
    unsigned int addr;
#endif
} GGBI2_Vtx;
typedef struct {
#ifdef RICE_BIG_ENDIAN
    /* big-endian host: members of each 32-bit word reversed */
    unsigned int cmd:8;
    unsigned int fmt:3;
    unsigned int siz:2;
    unsigned int :7;
    unsigned int width:12;
    unsigned int addr;
#else
    unsigned int    width:12;
    unsigned int    :7;
    unsigned int    siz:2;
    unsigned int    fmt:3;
    unsigned int    cmd:8;
    unsigned int    addr;
#endif
} GSetImg;
typedef struct {
#ifdef RICE_BIG_ENDIAN
    /* big-endian host: members of each 32-bit word reversed */
    unsigned int cmd:8;
    unsigned int pad:8;
    unsigned int prim_min_level:8;
    unsigned int prim_level:8;
    union {
        unsigned int color;
        struct {
            unsigned int fillcolor2:16;
            unsigned int fillcolor:16;
        };
        struct {
            unsigned int r:8;
            unsigned int g:8;
            unsigned int b:8;
            unsigned int a:8;
        };
    };
#else
    unsigned int    prim_level:8;
    unsigned int    prim_min_level:8;
    unsigned int    pad:8;
    unsigned int    cmd:8;

    union {
        unsigned int    color;
        struct {
            unsigned int fillcolor:16;
            unsigned int fillcolor2:16;
        };
        struct {
            unsigned int a:8;
            unsigned int b:8;
            unsigned int g:8;
            unsigned int r:8;
        };
    };
#endif
} GSetColor;
typedef struct {
#ifdef RICE_BIG_ENDIAN
    /* big-endian host: members of each 32-bit word reversed */
    unsigned int cmd:8;
    unsigned int param:8;
    unsigned int :16;
    unsigned int addr;
#else
    unsigned int    :16;
    unsigned int    param:8;
    unsigned int    cmd:8;
    unsigned int    addr;
#endif
} GGBI0_Dlist;
typedef struct {
#ifdef RICE_BIG_ENDIAN
    /* big-endian host: members of each 32-bit word reversed */
    unsigned int cmd:8;
    unsigned int :5;
    unsigned int push:1;
    unsigned int load:1;
    unsigned int projection:1;
    unsigned int len:16;
    unsigned int addr;
#else
    unsigned int    len:16;
    unsigned int    projection:1;
    unsigned int    load:1;
    unsigned int    push:1;
    unsigned int    :5;
    unsigned int    cmd:8;
    unsigned int    addr;
#endif
} GGBI0_Matrix;
typedef struct {
#ifdef RICE_BIG_ENDIAN
    /* big-endian host: members of each 32-bit word reversed */
    unsigned int cmd:8;
    unsigned int :24;
    unsigned int :31;
    unsigned int projection:1;
#else
    unsigned int    :24;
    unsigned int    cmd:8;
    unsigned int    projection:1;
    unsigned int    :31;
#endif
} GGBI0_PopMatrix;
typedef struct {
#ifdef RICE_BIG_ENDIAN
    /* big-endian host: members of each 32-bit word reversed */
    union {
        struct {
            unsigned int cmd:8;
            unsigned int len:16;
            unsigned int param:8;
        };
        struct {
            unsigned int cmd2:8;
            unsigned int len2:16;
            unsigned int :5;
            unsigned int projection:1;
            unsigned int load:1;
            unsigned int nopush:1;
        };
    };
    unsigned int addr;
#else
    union {
        struct {
            unsigned int    param:8;
            unsigned int    len:16;
            unsigned int    cmd:8;
        };
        struct {
            unsigned int    nopush:1;
            unsigned int    load:1;
            unsigned int    projection:1;
            unsigned int    :5;
            unsigned int    len2:16;
            unsigned int    cmd2:8;
        };
    };
    unsigned int    addr;
#endif
} GGBI2_Matrix;
typedef struct {
#ifdef RICE_BIG_ENDIAN
    /* big-endian host: members of each 32-bit word reversed */
    unsigned int cmd:8;
    unsigned int offset:16;
    unsigned int type:8;
    unsigned int value;
#else
    unsigned int    type:8;
    unsigned int    offset:16;
    unsigned int    cmd:8;
    unsigned int    value;
#endif
} GGBI0_MoveWord;
typedef struct {
#ifdef RICE_BIG_ENDIAN
    /* big-endian host: members of each 32-bit word reversed */
    unsigned int cmd:8;
    unsigned int type:8;
    unsigned int offset:16;
    unsigned int value;
#else
    unsigned int    offset:16;
    unsigned int    type:8;
    unsigned int    cmd:8;
    unsigned int    value;
#endif
} GGBI2_MoveWord;
typedef struct {
#ifdef RICE_BIG_ENDIAN
    /* big-endian host: members of each 32-bit word reversed */
    unsigned int cmd:8;
    unsigned int :10;
    unsigned int level:3;
    unsigned int tile:3;
    unsigned int :6;
    unsigned int enable_gbi2:1;
    unsigned int enable_gbi0:1;
    unsigned int scaleS:16;
    unsigned int scaleT:16;
#else
    unsigned int    enable_gbi0:1;
    unsigned int    enable_gbi2:1;
    unsigned int    :6;
    unsigned int    tile:3;
    unsigned int    level:3;
    unsigned int    :10;
    unsigned int    cmd:8;
    unsigned int    scaleT:16;
    unsigned int    scaleS:16;
#endif
} GTexture;
typedef struct {
#ifdef RICE_BIG_ENDIAN
    /* big-endian host: members of each 32-bit word reversed */
    unsigned int cmd:8;
    unsigned int sl:12;
    unsigned int tl:12;
    unsigned int pad:5;
    unsigned int tile:3;
    unsigned int sh:12;
    unsigned int th:12;
#else
    unsigned int    tl:12;
    unsigned int    sl:12;
    unsigned int    cmd:8;

    unsigned int    th:12;
    unsigned int    sh:12;
    unsigned int    tile:3;
    unsigned int    pad:5;
#endif
} Gloadtile;
typedef struct {
#ifdef RICE_BIG_ENDIAN
    /* big-endian host: members of each 32-bit word reversed */
    unsigned int cmd:8;
    unsigned int fmt:3;
    unsigned int siz:2;
    unsigned int pad0:1;
    unsigned int line:9;
    unsigned int tmem:9;
    unsigned int pad1:5;
    unsigned int tile:3;
    unsigned int palette:4;
    unsigned int ct:1;
    unsigned int mt:1;
    unsigned int maskt:4;
    unsigned int shiftt:4;
    unsigned int cs:1;
    unsigned int ms:1;
    unsigned int masks:4;
    unsigned int shifts:4;
#else
    unsigned int    tmem:9;
    unsigned int    line:9;
    unsigned int    pad0:1;
    unsigned int    siz:2;
    unsigned int    fmt:3;
    unsigned int    cmd:8;

    unsigned int    shifts:4;
    unsigned int    masks:4;
    unsigned int    ms:1;
    unsigned int    cs:1;
    unsigned int    shiftt:4;
    unsigned int    maskt:4;
    unsigned int    mt:1;
    unsigned int    ct:1;
    unsigned int    palette:4;
    unsigned int    tile:3;
    unsigned int    pad1:5;
#endif
} Gsettile;
typedef union {
#ifdef RICE_BIG_ENDIAN
    /* big-endian host: members of each 32-bit word reversed */
    struct {
        unsigned int w0;
        unsigned int w1;
        unsigned int w2;
        unsigned int w3;
    };
    struct {
        unsigned int cmd:8;
        unsigned int xl:12;
        unsigned int yl:12;
        unsigned int pad1:5;
        unsigned int tile:3;
        unsigned int xh:12;
        unsigned int yh:12;
        unsigned int s:16;
        unsigned int t:16;
        unsigned int dsdx:16;
        unsigned int dtdy:16;
    };
#else
    struct {
        unsigned int    w0;
        unsigned int    w1;
        unsigned int    w2;
        unsigned int    w3;
    };
    struct {
        unsigned int    yl:12;  /* Y coordinate of upper left   */
        unsigned int    xl:12;  /* X coordinate of upper left   */
        unsigned int    cmd:8;  /* command          */

        unsigned int    yh:12;  /* Y coordinate of lower right  */
        unsigned int    xh:12;  /* X coordinate of lower right  */
        unsigned int    tile:3; /* Tile descriptor index    */
        unsigned int    pad1:5; /* Padding          */

        unsigned int    t:16;   /* T texture coord at top left  */
        unsigned int    s:16;   /* S texture coord at top left  */

        unsigned int    dtdy:16;/* Change in T per change in Y  */
        unsigned int    dsdx:16;/* Change in S per change in X  */
    };
#endif
} Gtexrect;
typedef struct  {
#ifdef RICE_BIG_ENDIAN
    /* big-endian host: members of each 32-bit word reversed */
    uint32 type;
    uint32 image;
    uint16 tmem;
    uint16 tsize;
    uint16 tline;
    uint16 sid;
    uint32 flag;
    uint32 mask;
#else
       //Intel format
  uint32    type;   
  uint32    image;
  
  uint16    tsize;  
  uint16    tmem;   
  
  uint16    sid;    
  uint16    tline;  

  uint32    flag;   
  uint32    mask;   
#endif
} uObjTxtrBlock;
typedef struct  {
#ifdef RICE_BIG_ENDIAN
    /* big-endian host: members of each 32-bit word reversed */
    uint32 type;
    uint32 image;
    uint16 tmem;
    uint16 twidth;
    uint16 theight;
    uint16 sid;
    uint32 flag;
    uint32 mask;
#else
       //Intel Format
  uint32    type;   
  uint32    image;

  uint16    twidth; 
  uint16    tmem;   

  uint16    sid;    
  uint16    theight;

  uint32    flag;   
  uint32    mask;   
#endif
} uObjTxtrTile;
typedef struct  {
#ifdef RICE_BIG_ENDIAN
    /* big-endian host: members of each 32-bit word reversed */
    uint32 type;
    uint32 image;
    uint16 phead;
    uint16 pnum;
    uint16 zero;
    uint16 sid;
    uint32 flag;
    uint32 mask;
#else
       // Intel Format
  uint32    type;   
  uint32    image;
  
  uint16    pnum;   
  uint16    phead;  
  
  uint16    sid;    
  uint16   zero;    
  
  uint32    flag;   
  uint32    mask;   
#endif
} uObjTxtrTLUT;
typedef struct {
#ifdef RICE_BIG_ENDIAN
    /* big-endian host: members of each 32-bit word reversed */
    short objX;
    uint16 scaleW;
    uint16 imageW;
    uint16 paddingX;
    short objY;
    uint16 scaleH;
    uint16 imageH;
    uint16 paddingY;
    uint16 imageStride;
    uint16 imageAdrs;
    uint8 imageFmt;
    uint8 imageSiz;
    uint8 imagePal;
    uint8 imageFlags;
#else
        // Intel format
  uint16  scaleW;       
  short  objX;          
  
  uint16  paddingX;     
  uint16  imageW;       
  
  uint16  scaleH;       
  short  objY;          
  
  uint16  paddingY;     
  uint16  imageH;       
  
  uint16  imageAdrs;    
  uint16  imageStride;  

  uint8   imageFlags;   
  uint8   imagePal;     
  uint8   imageSiz;     
  uint8   imageFmt;     
#endif
} uObjSprite;
typedef struct {
#ifdef RICE_BIG_ENDIAN
    /* big-endian host: members of each 32-bit word reversed */
    s32 A;
    s32 B;
    s32 C;
    s32 D;
    short X;
    short Y;
    uint16 BaseScaleX;
    uint16 BaseScaleY;
#else
        // Intel format
  s32       A, B, C, D; 

  short     Y;          
  short     X;          

  uint16   BaseScaleY;  
  uint16   BaseScaleX;  
#endif
} uObjMtx;
typedef struct {
#ifdef RICE_BIG_ENDIAN
    /* big-endian host: members of each 32-bit word reversed */
    short X;
    short Y;
    uint16 BaseScaleX;
    uint16 BaseScaleY;
#else
        //Intel format
  short   Y;            
  short   X;            
  uint16   BaseScaleY;  
  uint16   BaseScaleX;  
#endif
} uObjSubMtx;
typedef struct  {
#ifdef RICE_BIG_ENDIAN
    /* big-endian host: members of each 32-bit word reversed */
    uint16 imageX;
    uint16 imageW;
    short frameX;
    uint16 frameW;
    uint16 imageY;
    uint16 imageH;
    short frameY;
    uint16 frameH;
    uint32 imagePtr;
    uint16 imageLoad;
    uint8 imageFmt;
    uint8 imageSiz;
    uint16 imagePal;
    uint16 imageFlip;
    uint16 tmemW;
    uint16 tmemH;
    uint16 tmemLoadSH;
    uint16 tmemLoadTH;
    uint16 tmemSizeW;
    uint16 tmemSize;
#else
       // Intel Format
  uint16    imageW;     
  uint16    imageX;     

  uint16    frameW;     
  short     frameX;     

  uint16    imageH;     
  uint16    imageY;     

  uint16    frameH;     
  short     frameY;     

  uint32    imagePtr;   

  uint8     imageSiz;   
  uint8     imageFmt;   
  uint16    imageLoad;  

  uint16    imageFlip;  
  uint16    imagePal;   

  uint16    tmemH;      
  uint16    tmemW;      
  uint16    tmemLoadTH; 
  uint16    tmemLoadSH; 
  uint16    tmemSize;   
  uint16    tmemSizeW;  
#endif
} uObjBg;
typedef struct  {
#ifdef RICE_BIG_ENDIAN
    /* big-endian host: members of each 32-bit word reversed */
    uint16 imageX;
    uint16 imageW;
    short frameX;
    uint16 frameW;
    uint16 imageY;
    uint16 imageH;
    short frameY;
    uint16 frameH;
    uint32 imagePtr;
    uint16 imageLoad;
    uint8 imageFmt;
    uint8 imageSiz;
    uint16 imagePal;
    uint16 imageFlip;
    uint16 scaleW;
    uint16 scaleH;
    s32 imageYorig;
    uint8 padding[4];
#else
   // Intel Format
  uint16    imageW;     
  uint16    imageX;     

  uint16    frameW;     
  short     frameX;     

  uint16    imageH;     
  uint16    imageY;     

  uint16    frameH;     
  short     frameY;     

  uint32    imagePtr;   

  uint8     imageSiz;   
  uint8     imageFmt;   
  uint16    imageLoad;  

  uint16    imageFlip;  
  uint16    imagePal;   

  uint16    scaleH;     
  uint16    scaleW;     

  s32       imageYorig; 
  uint8     padding[4];
#endif
} uObjScaleBg;
typedef struct {
#ifdef RICE_BIG_ENDIAN
    /* big-endian host: members of each 32-bit word reversed */
    uint32 SourceImagePointer;
    uint32 TlutPointer;
    short Stride;
    short SubImageWidth;
    short SubImageHeight;
    char SourceImageType;
    char SourceImageBitSize;
    short SourceImageOffsetS;
    short SourceImageOffsetT;
    char dummy[4];
#else
    // This is in Intel format
  uint32 SourceImagePointer;
  uint32 TlutPointer;

  short SubImageWidth;
  short Stride;

  char  SourceImageBitSize;
  char  SourceImageType;
  short SubImageHeight;

  short SourceImageOffsetT;
  short SourceImageOffsetS;

  char  dummy[4]; 
#endif
} SpriteStruct;
typedef struct
{
#ifdef RICE_BIG_ENDIAN
    /* big-endian host: members of each 32-bit word reversed */
    union {
        struct {
            unsigned int blender : 16;
            unsigned int tex_edge : 1;
            unsigned int force_bl : 1;
            unsigned int alpha_cvg_sel : 1;
            unsigned int cvg_x_alpha : 1;
            unsigned int zmode : 2;
            unsigned int cvg_dst : 2;
            unsigned int clr_on_cvg : 1;
            unsigned int im_rd : 1;
            unsigned int z_upd : 1;
            unsigned int z_cmp : 1;
            unsigned int aa_en : 1;
            unsigned int depth_source : 1;
            unsigned int alpha_compare : 2;
            unsigned int pad : 8;
            unsigned int atomic_prim : 1;
            unsigned int reserved : 1;
            unsigned int cycle_type : 2;
            unsigned int text_persp : 1;
            unsigned int text_detail : 1;
            unsigned int text_sharpen : 1;
            unsigned int text_lod : 1;
            unsigned int text_tlut : 2;
            unsigned int text_filt : 2;
            unsigned int text_conv : 3;
            unsigned int key_en : 1;
            unsigned int rgb_dither : 2;
            unsigned int alpha_dither : 2;
            unsigned int blend_mask : 4;
        };
        uint64 _u64;
        uint32 _u32[2];
    };
#else
    union
    {
        struct
        {
            // Low bits
            unsigned int        alpha_compare : 2;          // 0..1
            unsigned int        depth_source : 1;           // 2..2

        //  unsigned int        render_mode : 13;           // 3..15
            unsigned int        aa_en : 1;                  // 3
            unsigned int        z_cmp : 1;                  // 4
            unsigned int        z_upd : 1;                  // 5
            unsigned int        im_rd : 1;                  // 6
            unsigned int        clr_on_cvg : 1;             // 7

            unsigned int        cvg_dst : 2;                // 8..9
            unsigned int        zmode : 2;                  // 10..11

            unsigned int        cvg_x_alpha : 1;            // 12
            unsigned int        alpha_cvg_sel : 1;          // 13
            unsigned int        force_bl : 1;               // 14
            unsigned int        tex_edge : 1;               // 15 - Not used

            unsigned int        blender : 16;               // 16..31 (Defined in RDP_BlenderSetting)

            // High bits
            unsigned int        blend_mask : 4;             // 0..3 - not supported
            unsigned int        alpha_dither : 2;           // 4..5
            unsigned int        rgb_dither : 2;             // 6..7
            
            unsigned int        key_en : 1;             // 8..8
            unsigned int        text_conv : 3;              // 9..11
            unsigned int        text_filt : 2;              // 12..13
            unsigned int        text_tlut : 2;              // 14..15

            unsigned int        text_lod : 1;               // 16..16
            unsigned int        text_sharpen : 1;           // 17..18
            unsigned int        text_detail : 1;            // 17..18
            unsigned int        text_persp : 1;             // 19..19
            unsigned int        cycle_type : 2;             // 20..21
            unsigned int        reserved : 1;               // 22..22 - not supported
            unsigned int        atomic_prim : 1;                // 23..23

            unsigned int        pad : 8;                    // 24..31 - padding

        };
        uint64          _u64;
        uint32          _u32[2];
    };
#endif
} RDP_OtherMode;
typedef struct
{
#ifdef RICE_BIG_ENDIAN
    /* big-endian host: this struct is read through a cast of a uint16 (the
     * blender bits), whose bits 15..0 occupy the first 16 allocated bits */
    unsigned int    c1_m1a:2;
    unsigned int    c2_m1a:2;
    unsigned int    c1_m1b:2;
    unsigned int    c2_m1b:2;
    unsigned int    c1_m2a:2;
    unsigned int    c2_m2a:2;
    unsigned int    c1_m2b:2;
    unsigned int    c2_m2b:2;
#else
    unsigned int    c2_m2b:2; // M (cycle 2)
    unsigned int    c1_m2b:2; // M (cycle 1)
    unsigned int    c2_m2a:2; // B (cycle 2)
    unsigned int    c1_m2a:2; // B (cycle 1)
    unsigned int    c2_m1b:2; // P (cycle 2)
    unsigned int    c1_m1b:2; // P (cycle 1)
    unsigned int    c2_m1a:2; // A (cycle 2)
    unsigned int    c1_m1a:2; // A (cycle 1)
#endif
} RDP_BlenderSetting;
typedef struct{
#ifdef RICE_BIG_ENDIAN
    /* big-endian host: members of each 32-bit word reversed */
    uint32 SourceImagePointer;
    uint32 TlutPointer;
    short Stride;
    short SubImageWidth;
    short SubImageHeight;
    char SourceImageType;
    char SourceImageBitSize;
    short scaleX;
    short scaleY;
    char dummy1[2];
    short SourceImageOffsetS;
    short SourceImageOffsetT;
    short px;
    short py;
    char dummy2[2];
#else
    uint32 SourceImagePointer;
    uint32 TlutPointer;

    short SubImageWidth;
    short Stride;

    char  SourceImageBitSize;
    char  SourceImageType;
    short SubImageHeight;

    short scaleY;
    short scaleX;

    short SourceImageOffsetS;
    char  dummy1[2]; 

    short px;
    short SourceImageOffsetT;

    char  dummy2[2]; 
    short py;

#endif
} PuzzleMasterSprite;
typedef struct
{
#ifdef RICE_BIG_ENDIAN
    /* big-endian host: members of each 32-bit word reversed */
    short x;
    short y;
    short z;
    short flag;
    short tu;
    short tv;
    union {
        struct {
            uint8 r;
            uint8 g;
            uint8 b;
            uint8 a;
        } rgba;
        struct {
            char nx;
            char ny;
            char nz;
            char na;
        } norma;
    };
#else
    short y;
    short x;
    
    short flag;
    short z;
    
    short tv;
    short tu;
    
    union {
        struct {
            uint8 a;
            uint8 b;
            uint8 g;
            uint8 r;
        } rgba;
        struct {
            char na;
            char nz;    // b
            char ny;    //g
            char nx;    //r
        } norma;
    };
#endif
} FiddledVtx;
typedef struct 
{
#ifdef RICE_BIG_ENDIAN
    /* big-endian host: members of each 32-bit word reversed */
    short x;
    short y;
    short z;
    uint16 cidx;
    short s;
    short t;
#else
    short y;
    short   x;
    uint16  cidx;
    short z;
    short t;
    short s;
#endif
} N64VtxPD;
typedef struct {
#ifdef RICE_BIG_ENDIAN
    /* big-endian host: members of each 32-bit word reversed */
    float x;
    float y;
    float z;
    float rhw;
    union {
        COLOR dcDiffuse;
        struct {
            uint8 a;
            uint8 r;
            uint8 g;
            uint8 b;
        };
    };
    TexCord tcord[2];
#else
    float x,y,z;
    float rhw;
    union {
        COLOR  dcDiffuse;
        struct {
            uint8 b;
            uint8 g;
            uint8 r;
            uint8 a;
        };
    };
    TexCord tcord[2];
#endif
} TLITVERTEX, *LPTLITVERTEX;
typedef struct {
#ifdef RICE_BIG_ENDIAN
    /* big-endian host: members of each 32-bit word reversed */
    float x;
    float y;
    float z;
    float rhw;
    union {
        COLOR dcDiffuse;
        struct {
            uint8 a;
            uint8 r;
            uint8 g;
            uint8 b;
        };
    };
#else
    float x,y,z;
    float rhw;
    union {
        COLOR  dcDiffuse;
        struct {
            uint8 b;
            uint8 g;
            uint8 r;
            uint8 a;
        };
    };
#endif
} LITVERTEX, *LPLITVERTEX;
typedef struct
{
#ifdef RICE_BIG_ENDIAN
    /* big-endian host: members of each 32-bit word reversed */
    float x;
    float y;
    float z;
    float nx;
    float ny;
    float nz;
    union {
        COLOR dcDiffuse;
        struct {
            uint8 a;
            uint8 r;
            uint8 g;
            uint8 b;
        };
    };
    float u;
    float v;
#else
    float x,y,z;
    float nx,ny,nz;
    union {
        COLOR  dcDiffuse;
        struct {
            uint8 b;
            uint8 g;
            uint8 r;
            uint8 a;
        };
    };
    float u,v;
#endif
}EXTERNAL_VERTEX, *LPSHADERVERTEX;
typedef struct
{
#ifdef RICE_BIG_ENDIAN
    /* big-endian host: members of each 32-bit word reversed */
    union {
        struct {
            float x;
            float y;
            float z;
            float range;
        };
    };
    union {
        struct {
            uint8 a;
            uint8 b;
            uint8 g;
            uint8 r;
        };
        uint32 col;
    };
    union {
        struct {
            float fr;
            float fg;
            float fb;
            float fa;
        };
        float fcolors[4];
    };
    union {
        struct {
            float tx;
            float ty;
            float tz;
            float tdummy;
        };
    };
    union {
        struct {
            float ox;
            float oy;
            float oz;
            float odummy;
        };
    };
#else
    union {
        struct {
            float x;
            float y;
            float z;
            float range;        // Range == 0  for directional light
                                // Range != 0  for point light, Zelda MM
        };
    };

    union {
        struct {
            uint8 r;
            uint8 g;
            uint8 b;
            uint8 a;
        };
        uint32 col;
    };

    union {
        struct {
            float fr;
            float fg;
            float fb;
            float fa;
        };
        float fcolors[4];
    };

    union {
        struct {
            float tx;
            float ty;
            float tz;
            float tdummy;
        };
    };

    union {
        struct {
            float ox;
            float oy;
            float oz;
            float odummy;
        };
    };
#endif
} Light;
typedef struct{
#ifdef RICE_BIG_ENDIAN
    /* big-endian host: members of each 32-bit word reversed */
    short x;
    short y;
    short z;
    short flag;
#else
    short y;
    short x;
    short flag;
    short z;
#endif
} RS_Vtx_XYZ;
typedef union {
#ifdef RICE_BIG_ENDIAN
    /* big-endian host: members of each 32-bit word reversed */
    struct {
        uint8 r;
        uint8 g;
        uint8 b;
        uint8 a;
    };
    struct {
        char nx;
        char ny;
        char nz;
        char na;
    };
#else
    struct {
        uint8 a;
        uint8 b;
        uint8 g;
        uint8 r;
    };
    struct {
        char na;    //a
        char nz;    //b
        char ny;    //g
        char nx;    //r
    };
#endif
} RS_Vtx_Color;
static unsigned int mem[64];
static void fill(unsigned seed) { for (int i = 0; i < 64; ++i) {
  unsigned w = 0; for (int k = 0; k < 4; ++k) w = (w << 8) | ((seed + 4 * i + k) * 37u + 11u) & 0xFF; mem[i] = w; } }
int main() {
fill(0);
printf("%s %s %lld\n", "Gwords", "w0", (long long)((*(Gwords*)mem).w0));
printf("%s %s %lld\n", "Gwords", "arg0", (long long)((*(Gwords*)mem).arg0));
printf("%s %s %lld\n", "Gwords", "cmd", (long long)((*(Gwords*)mem).cmd));
printf("%s %s %lld\n", "Gwords", "w1", (long long)((*(Gwords*)mem).w1));
printf("%s %s %lld\n", "GGBI0_Tri1", "w0", (long long)((*(GGBI0_Tri1*)mem).w0));
printf("%s %s %lld\n", "GGBI0_Tri1", "v2", (long long)((*(GGBI0_Tri1*)mem).v2));
printf("%s %s %lld\n", "GGBI0_Tri1", "v1", (long long)((*(GGBI0_Tri1*)mem).v1));
printf("%s %s %lld\n", "GGBI0_Tri1", "v0", (long long)((*(GGBI0_Tri1*)mem).v0));
printf("%s %s %lld\n", "GGBI0_Tri1", "flag", (long long)((*(GGBI0_Tri1*)mem).flag));
printf("%s %s %lld\n", "GGBI2_Tri1", "v0", (long long)((*(GGBI2_Tri1*)mem).v0));
printf("%s %s %lld\n", "GGBI2_Tri1", "v1", (long long)((*(GGBI2_Tri1*)mem).v1));
printf("%s %s %lld\n", "GGBI2_Tri1", "v2", (long long)((*(GGBI2_Tri1*)mem).v2));
printf("%s %s %lld\n", "GGBI2_Tri1", "cmd", (long long)((*(GGBI2_Tri1*)mem).cmd));
printf("%s %s %lld\n", "GGBI2_Tri1", "pad", (long long)((*(GGBI2_Tri1*)mem).pad));
printf("%s %s %lld\n", "GGBI2_Tri1", "flag", (long long)((*(GGBI2_Tri1*)mem).flag));
printf("%s %s %lld\n", "GGBI2_Tri2", "v3", (long long)((*(GGBI2_Tri2*)mem).v3));
printf("%s %s %lld\n", "GGBI2_Tri2", "v4", (long long)((*(GGBI2_Tri2*)mem).v4));
printf("%s %s %lld\n", "GGBI2_Tri2", "v5", (long long)((*(GGBI2_Tri2*)mem).v5));
printf("%s %s %lld\n", "GGBI2_Tri2", "cmd", (long long)((*(GGBI2_Tri2*)mem).cmd));
printf("%s %s %lld\n", "GGBI2_Tri2", "v0", (long long)((*(GGBI2_Tri2*)mem).v0));
printf("%s %s %lld\n", "GGBI2_Tri2", "v1", (long long)((*(GGBI2_Tri2*)mem).v1));
printf("%s %s %lld\n", "GGBI2_Tri2", "v2", (long long)((*(GGBI2_Tri2*)mem).v2));
printf("%s %s %lld\n", "GGBI2_Tri2", "flag", (long long)((*(GGBI2_Tri2*)mem).flag));
printf("%s %s %lld\n", "GGBI0_Ln3DTri2", "w0", (long long)((*(GGBI0_Ln3DTri2*)mem).w0));
printf("%s %s %lld\n", "GGBI0_Ln3DTri2", "v2", (long long)((*(GGBI0_Ln3DTri2*)mem).v2));
printf("%s %s %lld\n", "GGBI0_Ln3DTri2", "v1", (long long)((*(GGBI0_Ln3DTri2*)mem).v1));
printf("%s %s %lld\n", "GGBI0_Ln3DTri2", "v0", (long long)((*(GGBI0_Ln3DTri2*)mem).v0));
printf("%s %s %lld\n", "GGBI0_Ln3DTri2", "v3", (long long)((*(GGBI0_Ln3DTri2*)mem).v3));
printf("%s %s %lld\n", "GGBI1_Tri2", "v5", (long long)((*(GGBI1_Tri2*)mem).v5));
printf("%s %s %lld\n", "GGBI1_Tri2", "v4", (long long)((*(GGBI1_Tri2*)mem).v4));
printf("%s %s %lld\n", "GGBI1_Tri2", "v3", (long long)((*(GGBI1_Tri2*)mem).v3));
printf("%s %s %lld\n", "GGBI1_Tri2", "cmd", (long long)((*(GGBI1_Tri2*)mem).cmd));
printf("%s %s %lld\n", "GGBI1_Tri2", "v2", (long long)((*(GGBI1_Tri2*)mem).v2));
printf("%s %s %lld\n", "GGBI1_Tri2", "v1", (long long)((*(GGBI1_Tri2*)mem).v1));
printf("%s %s %lld\n", "GGBI1_Tri2", "v0", (long long)((*(GGBI1_Tri2*)mem).v0));
printf("%s %s %lld\n", "GGBI1_Tri2", "flag", (long long)((*(GGBI1_Tri2*)mem).flag));
printf("%s %s %lld\n", "GGBI2_Line3D", "v3", (long long)((*(GGBI2_Line3D*)mem).v3));
printf("%s %s %lld\n", "GGBI2_Line3D", "v4", (long long)((*(GGBI2_Line3D*)mem).v4));
printf("%s %s %lld\n", "GGBI2_Line3D", "v5", (long long)((*(GGBI2_Line3D*)mem).v5));
printf("%s %s %lld\n", "GGBI2_Line3D", "cmd", (long long)((*(GGBI2_Line3D*)mem).cmd));
printf("%s %s %lld\n", "GGBI2_Line3D", "v0", (long long)((*(GGBI2_Line3D*)mem).v0));
printf("%s %s %lld\n", "GGBI2_Line3D", "v1", (long long)((*(GGBI2_Line3D*)mem).v1));
printf("%s %s %lld\n", "GGBI2_Line3D", "v2", (long long)((*(GGBI2_Line3D*)mem).v2));
printf("%s %s %lld\n", "GGBI2_Line3D", "flag", (long long)((*(GGBI2_Line3D*)mem).flag));
printf("%s %s %lld\n", "GGBI0_Vtx", "len", (long long)((*(GGBI0_Vtx*)mem).len));
printf("%s %s %lld\n", "GGBI0_Vtx", "v0", (long long)((*(GGBI0_Vtx*)mem).v0));
printf("%s %s %lld\n", "GGBI0_Vtx", "n", (long long)((*(GGBI0_Vtx*)mem).n));
printf("%s %s %lld\n", "GGBI0_Vtx", "cmd", (long long)((*(GGBI0_Vtx*)mem).cmd));
printf("%s %s %lld\n", "GGBI0_Vtx", "addr", (long long)((*(GGBI0_Vtx*)mem).addr));
printf("%s %s %lld\n", "GGBI1_Vtx", "len", (long long)((*(GGBI1_Vtx*)mem).len));
printf("%s %s %lld\n", "GGBI1_Vtx", "n", (long long)((*(GGBI1_Vtx*)mem).n));
printf("%s %s %lld\n", "GGBI1_Vtx", "v0", (long long)((*(GGBI1_Vtx*)mem).v0));
printf("%s %s %lld\n", "GGBI1_Vtx", "cmd", (long long)((*(GGBI1_Vtx*)mem).cmd));
printf("%s %s %lld\n", "GGBI1_Vtx", "addr", (long long)((*(GGBI1_Vtx*)mem).addr));
printf("%s %s %lld\n", "GGBI2_Vtx", "vend", (long long)((*(GGBI2_Vtx*)mem).vend));
printf("%s %s %lld\n", "GGBI2_Vtx", "n", (long long)((*(GGBI2_Vtx*)mem).n));
printf("%s %s %lld\n", "GGBI2_Vtx", "cmd", (long long)((*(GGBI2_Vtx*)mem).cmd));
printf("%s %s %lld\n", "GGBI2_Vtx", "addr", (long long)((*(GGBI2_Vtx*)mem).addr));
printf("%s %s %lld\n", "GSetImg", "width", (long long)((*(GSetImg*)mem).width));
printf("%s %s %lld\n", "GSetImg", "siz", (long long)((*(GSetImg*)mem).siz));
printf("%s %s %lld\n", "GSetImg", "fmt", (long long)((*(GSetImg*)mem).fmt));
printf("%s %s %lld\n", "GSetImg", "cmd", (long long)((*(GSetImg*)mem).cmd));
printf("%s %s %lld\n", "GSetImg", "addr", (long long)((*(GSetImg*)mem).addr));
printf("%s %s %lld\n", "GSetColor", "prim_level", (long long)((*(GSetColor*)mem).prim_level));
printf("%s %s %lld\n", "GSetColor", "prim_min_level", (long long)((*(GSetColor*)mem).prim_min_level));
printf("%s %s %lld\n", "GSetColor", "pad", (long long)((*(GSetColor*)mem).pad));
printf("%s %s %lld\n", "GSetColor", "cmd", (long long)((*(GSetColor*)mem).cmd));
printf("%s %s %lld\n", "GSetColor", "color", (long long)((*(GSetColor*)mem).color));
printf("%s %s %lld\n", "GSetColor", "fillcolor", (long long)((*(GSetColor*)mem).fillcolor));
printf("%s %s %lld\n", "GSetColor", "fillcolor2", (long long)((*(GSetColor*)mem).fillcolor2));
printf("%s %s %lld\n", "GSetColor", "a", (long long)((*(GSetColor*)mem).a));
printf("%s %s %lld\n", "GSetColor", "b", (long long)((*(GSetColor*)mem).b));
printf("%s %s %lld\n", "GSetColor", "g", (long long)((*(GSetColor*)mem).g));
printf("%s %s %lld\n", "GSetColor", "r", (long long)((*(GSetColor*)mem).r));
printf("%s %s %lld\n", "GGBI0_Dlist", "param", (long long)((*(GGBI0_Dlist*)mem).param));
printf("%s %s %lld\n", "GGBI0_Dlist", "cmd", (long long)((*(GGBI0_Dlist*)mem).cmd));
printf("%s %s %lld\n", "GGBI0_Dlist", "addr", (long long)((*(GGBI0_Dlist*)mem).addr));
printf("%s %s %lld\n", "GGBI0_Matrix", "len", (long long)((*(GGBI0_Matrix*)mem).len));
printf("%s %s %lld\n", "GGBI0_Matrix", "projection", (long long)((*(GGBI0_Matrix*)mem).projection));
printf("%s %s %lld\n", "GGBI0_Matrix", "load", (long long)((*(GGBI0_Matrix*)mem).load));
printf("%s %s %lld\n", "GGBI0_Matrix", "push", (long long)((*(GGBI0_Matrix*)mem).push));
printf("%s %s %lld\n", "GGBI0_Matrix", "cmd", (long long)((*(GGBI0_Matrix*)mem).cmd));
printf("%s %s %lld\n", "GGBI0_Matrix", "addr", (long long)((*(GGBI0_Matrix*)mem).addr));
printf("%s %s %lld\n", "GGBI0_PopMatrix", "cmd", (long long)((*(GGBI0_PopMatrix*)mem).cmd));
printf("%s %s %lld\n", "GGBI0_PopMatrix", "projection", (long long)((*(GGBI0_PopMatrix*)mem).projection));
printf("%s %s %lld\n", "GGBI2_Matrix", "param", (long long)((*(GGBI2_Matrix*)mem).param));
printf("%s %s %lld\n", "GGBI2_Matrix", "len", (long long)((*(GGBI2_Matrix*)mem).len));
printf("%s %s %lld\n", "GGBI2_Matrix", "cmd", (long long)((*(GGBI2_Matrix*)mem).cmd));
printf("%s %s %lld\n", "GGBI2_Matrix", "nopush", (long long)((*(GGBI2_Matrix*)mem).nopush));
printf("%s %s %lld\n", "GGBI2_Matrix", "load", (long long)((*(GGBI2_Matrix*)mem).load));
printf("%s %s %lld\n", "GGBI2_Matrix", "projection", (long long)((*(GGBI2_Matrix*)mem).projection));
printf("%s %s %lld\n", "GGBI2_Matrix", "len2", (long long)((*(GGBI2_Matrix*)mem).len2));
printf("%s %s %lld\n", "GGBI2_Matrix", "cmd2", (long long)((*(GGBI2_Matrix*)mem).cmd2));
printf("%s %s %lld\n", "GGBI2_Matrix", "addr", (long long)((*(GGBI2_Matrix*)mem).addr));
printf("%s %s %lld\n", "GGBI0_MoveWord", "type", (long long)((*(GGBI0_MoveWord*)mem).type));
printf("%s %s %lld\n", "GGBI0_MoveWord", "offset", (long long)((*(GGBI0_MoveWord*)mem).offset));
printf("%s %s %lld\n", "GGBI0_MoveWord", "cmd", (long long)((*(GGBI0_MoveWord*)mem).cmd));
printf("%s %s %lld\n", "GGBI0_MoveWord", "value", (long long)((*(GGBI0_MoveWord*)mem).value));
printf("%s %s %lld\n", "GGBI2_MoveWord", "offset", (long long)((*(GGBI2_MoveWord*)mem).offset));
printf("%s %s %lld\n", "GGBI2_MoveWord", "type", (long long)((*(GGBI2_MoveWord*)mem).type));
printf("%s %s %lld\n", "GGBI2_MoveWord", "cmd", (long long)((*(GGBI2_MoveWord*)mem).cmd));
printf("%s %s %lld\n", "GGBI2_MoveWord", "value", (long long)((*(GGBI2_MoveWord*)mem).value));
printf("%s %s %lld\n", "GTexture", "enable_gbi0", (long long)((*(GTexture*)mem).enable_gbi0));
printf("%s %s %lld\n", "GTexture", "enable_gbi2", (long long)((*(GTexture*)mem).enable_gbi2));
printf("%s %s %lld\n", "GTexture", "tile", (long long)((*(GTexture*)mem).tile));
printf("%s %s %lld\n", "GTexture", "level", (long long)((*(GTexture*)mem).level));
printf("%s %s %lld\n", "GTexture", "cmd", (long long)((*(GTexture*)mem).cmd));
printf("%s %s %lld\n", "GTexture", "scaleT", (long long)((*(GTexture*)mem).scaleT));
printf("%s %s %lld\n", "GTexture", "scaleS", (long long)((*(GTexture*)mem).scaleS));
printf("%s %s %lld\n", "Gloadtile", "tl", (long long)((*(Gloadtile*)mem).tl));
printf("%s %s %lld\n", "Gloadtile", "sl", (long long)((*(Gloadtile*)mem).sl));
printf("%s %s %lld\n", "Gloadtile", "cmd", (long long)((*(Gloadtile*)mem).cmd));
printf("%s %s %lld\n", "Gloadtile", "th", (long long)((*(Gloadtile*)mem).th));
printf("%s %s %lld\n", "Gloadtile", "sh", (long long)((*(Gloadtile*)mem).sh));
printf("%s %s %lld\n", "Gloadtile", "tile", (long long)((*(Gloadtile*)mem).tile));
printf("%s %s %lld\n", "Gloadtile", "pad", (long long)((*(Gloadtile*)mem).pad));
printf("%s %s %lld\n", "Gsettile", "tmem", (long long)((*(Gsettile*)mem).tmem));
printf("%s %s %lld\n", "Gsettile", "line", (long long)((*(Gsettile*)mem).line));
printf("%s %s %lld\n", "Gsettile", "pad0", (long long)((*(Gsettile*)mem).pad0));
printf("%s %s %lld\n", "Gsettile", "siz", (long long)((*(Gsettile*)mem).siz));
printf("%s %s %lld\n", "Gsettile", "fmt", (long long)((*(Gsettile*)mem).fmt));
printf("%s %s %lld\n", "Gsettile", "cmd", (long long)((*(Gsettile*)mem).cmd));
printf("%s %s %lld\n", "Gsettile", "shifts", (long long)((*(Gsettile*)mem).shifts));
printf("%s %s %lld\n", "Gsettile", "masks", (long long)((*(Gsettile*)mem).masks));
printf("%s %s %lld\n", "Gsettile", "ms", (long long)((*(Gsettile*)mem).ms));
printf("%s %s %lld\n", "Gsettile", "cs", (long long)((*(Gsettile*)mem).cs));
printf("%s %s %lld\n", "Gsettile", "shiftt", (long long)((*(Gsettile*)mem).shiftt));
printf("%s %s %lld\n", "Gsettile", "maskt", (long long)((*(Gsettile*)mem).maskt));
printf("%s %s %lld\n", "Gsettile", "mt", (long long)((*(Gsettile*)mem).mt));
printf("%s %s %lld\n", "Gsettile", "ct", (long long)((*(Gsettile*)mem).ct));
printf("%s %s %lld\n", "Gsettile", "palette", (long long)((*(Gsettile*)mem).palette));
printf("%s %s %lld\n", "Gsettile", "tile", (long long)((*(Gsettile*)mem).tile));
printf("%s %s %lld\n", "Gsettile", "pad1", (long long)((*(Gsettile*)mem).pad1));
printf("%s %s %lld\n", "Gtexrect", "w0", (long long)((*(Gtexrect*)mem).w0));
printf("%s %s %lld\n", "Gtexrect", "w1", (long long)((*(Gtexrect*)mem).w1));
printf("%s %s %lld\n", "Gtexrect", "w2", (long long)((*(Gtexrect*)mem).w2));
printf("%s %s %lld\n", "Gtexrect", "w3", (long long)((*(Gtexrect*)mem).w3));
printf("%s %s %lld\n", "Gtexrect", "yl", (long long)((*(Gtexrect*)mem).yl));
printf("%s %s %lld\n", "Gtexrect", "xl", (long long)((*(Gtexrect*)mem).xl));
printf("%s %s %lld\n", "Gtexrect", "cmd", (long long)((*(Gtexrect*)mem).cmd));
printf("%s %s %lld\n", "Gtexrect", "yh", (long long)((*(Gtexrect*)mem).yh));
printf("%s %s %lld\n", "Gtexrect", "xh", (long long)((*(Gtexrect*)mem).xh));
printf("%s %s %lld\n", "Gtexrect", "tile", (long long)((*(Gtexrect*)mem).tile));
printf("%s %s %lld\n", "Gtexrect", "pad1", (long long)((*(Gtexrect*)mem).pad1));
printf("%s %s %lld\n", "Gtexrect", "t", (long long)((*(Gtexrect*)mem).t));
printf("%s %s %lld\n", "Gtexrect", "s", (long long)((*(Gtexrect*)mem).s));
printf("%s %s %lld\n", "Gtexrect", "dtdy", (long long)((*(Gtexrect*)mem).dtdy));
printf("%s %s %lld\n", "Gtexrect", "dsdx", (long long)((*(Gtexrect*)mem).dsdx));
printf("%s %s %lld\n", "uObjTxtrBlock", "type", (long long)((*(uObjTxtrBlock*)mem).type));
printf("%s %s %lld\n", "uObjTxtrBlock", "image", (long long)((*(uObjTxtrBlock*)mem).image));
printf("%s %s %lld\n", "uObjTxtrBlock", "tsize", (long long)((*(uObjTxtrBlock*)mem).tsize));
printf("%s %s %lld\n", "uObjTxtrBlock", "tmem", (long long)((*(uObjTxtrBlock*)mem).tmem));
printf("%s %s %lld\n", "uObjTxtrBlock", "sid", (long long)((*(uObjTxtrBlock*)mem).sid));
printf("%s %s %lld\n", "uObjTxtrBlock", "tline", (long long)((*(uObjTxtrBlock*)mem).tline));
printf("%s %s %lld\n", "uObjTxtrBlock", "flag", (long long)((*(uObjTxtrBlock*)mem).flag));
printf("%s %s %lld\n", "uObjTxtrBlock", "mask", (long long)((*(uObjTxtrBlock*)mem).mask));
printf("%s %s %lld\n", "uObjTxtrTile", "type", (long long)((*(uObjTxtrTile*)mem).type));
printf("%s %s %lld\n", "uObjTxtrTile", "image", (long long)((*(uObjTxtrTile*)mem).image));
printf("%s %s %lld\n", "uObjTxtrTile", "twidth", (long long)((*(uObjTxtrTile*)mem).twidth));
printf("%s %s %lld\n", "uObjTxtrTile", "tmem", (long long)((*(uObjTxtrTile*)mem).tmem));
printf("%s %s %lld\n", "uObjTxtrTile", "sid", (long long)((*(uObjTxtrTile*)mem).sid));
printf("%s %s %lld\n", "uObjTxtrTile", "theight", (long long)((*(uObjTxtrTile*)mem).theight));
printf("%s %s %lld\n", "uObjTxtrTile", "flag", (long long)((*(uObjTxtrTile*)mem).flag));
printf("%s %s %lld\n", "uObjTxtrTile", "mask", (long long)((*(uObjTxtrTile*)mem).mask));
printf("%s %s %lld\n", "uObjTxtrTLUT", "type", (long long)((*(uObjTxtrTLUT*)mem).type));
printf("%s %s %lld\n", "uObjTxtrTLUT", "image", (long long)((*(uObjTxtrTLUT*)mem).image));
printf("%s %s %lld\n", "uObjTxtrTLUT", "pnum", (long long)((*(uObjTxtrTLUT*)mem).pnum));
printf("%s %s %lld\n", "uObjTxtrTLUT", "phead", (long long)((*(uObjTxtrTLUT*)mem).phead));
printf("%s %s %lld\n", "uObjTxtrTLUT", "sid", (long long)((*(uObjTxtrTLUT*)mem).sid));
printf("%s %s %lld\n", "uObjTxtrTLUT", "zero", (long long)((*(uObjTxtrTLUT*)mem).zero));
printf("%s %s %lld\n", "uObjTxtrTLUT", "flag", (long long)((*(uObjTxtrTLUT*)mem).flag));
printf("%s %s %lld\n", "uObjTxtrTLUT", "mask", (long long)((*(uObjTxtrTLUT*)mem).mask));
printf("%s %s %lld\n", "uObjSprite", "scaleW", (long long)((*(uObjSprite*)mem).scaleW));
printf("%s %s %lld\n", "uObjSprite", "objX", (long long)((*(uObjSprite*)mem).objX));
printf("%s %s %lld\n", "uObjSprite", "imageW", (long long)((*(uObjSprite*)mem).imageW));
printf("%s %s %lld\n", "uObjSprite", "scaleH", (long long)((*(uObjSprite*)mem).scaleH));
printf("%s %s %lld\n", "uObjSprite", "objY", (long long)((*(uObjSprite*)mem).objY));
printf("%s %s %lld\n", "uObjSprite", "imageH", (long long)((*(uObjSprite*)mem).imageH));
printf("%s %s %lld\n", "uObjSprite", "imageAdrs", (long long)((*(uObjSprite*)mem).imageAdrs));
printf("%s %s %lld\n", "uObjSprite", "imageStride", (long long)((*(uObjSprite*)mem).imageStride));
printf("%s %s %lld\n", "uObjSprite", "imageFlags", (long long)((*(uObjSprite*)mem).imageFlags));
printf("%s %s %lld\n", "uObjSprite", "imagePal", (long long)((*(uObjSprite*)mem).imagePal));
printf("%s %s %lld\n", "uObjSprite", "imageSiz", (long long)((*(uObjSprite*)mem).imageSiz));
printf("%s %s %lld\n", "uObjSprite", "imageFmt", (long long)((*(uObjSprite*)mem).imageFmt));
printf("%s %s %lld\n", "uObjMtx", "A", (long long)((*(uObjMtx*)mem).A));
printf("%s %s %lld\n", "uObjMtx", "B", (long long)((*(uObjMtx*)mem).B));
printf("%s %s %lld\n", "uObjMtx", "C", (long long)((*(uObjMtx*)mem).C));
printf("%s %s %lld\n", "uObjMtx", "D", (long long)((*(uObjMtx*)mem).D));
printf("%s %s %lld\n", "uObjMtx", "Y", (long long)((*(uObjMtx*)mem).Y));
printf("%s %s %lld\n", "uObjMtx", "X", (long long)((*(uObjMtx*)mem).X));
printf("%s %s %lld\n", "uObjMtx", "BaseScaleY", (long long)((*(uObjMtx*)mem).BaseScaleY));
printf("%s %s %lld\n", "uObjMtx", "BaseScaleX", (long long)((*(uObjMtx*)mem).BaseScaleX));
printf("%s %s %lld\n", "uObjSubMtx", "Y", (long long)((*(uObjSubMtx*)mem).Y));
printf("%s %s %lld\n", "uObjSubMtx", "X", (long long)((*(uObjSubMtx*)mem).X));
printf("%s %s %lld\n", "uObjSubMtx", "BaseScaleY", (long long)((*(uObjSubMtx*)mem).BaseScaleY));
printf("%s %s %lld\n", "uObjSubMtx", "BaseScaleX", (long long)((*(uObjSubMtx*)mem).BaseScaleX));
printf("%s %s %lld\n", "uObjBg", "imageW", (long long)((*(uObjBg*)mem).imageW));
printf("%s %s %lld\n", "uObjBg", "imageX", (long long)((*(uObjBg*)mem).imageX));
printf("%s %s %lld\n", "uObjBg", "frameW", (long long)((*(uObjBg*)mem).frameW));
printf("%s %s %lld\n", "uObjBg", "frameX", (long long)((*(uObjBg*)mem).frameX));
printf("%s %s %lld\n", "uObjBg", "imageH", (long long)((*(uObjBg*)mem).imageH));
printf("%s %s %lld\n", "uObjBg", "imageY", (long long)((*(uObjBg*)mem).imageY));
printf("%s %s %lld\n", "uObjBg", "frameH", (long long)((*(uObjBg*)mem).frameH));
printf("%s %s %lld\n", "uObjBg", "frameY", (long long)((*(uObjBg*)mem).frameY));
printf("%s %s %lld\n", "uObjBg", "imagePtr", (long long)((*(uObjBg*)mem).imagePtr));
printf("%s %s %lld\n", "uObjBg", "imageSiz", (long long)((*(uObjBg*)mem).imageSiz));
printf("%s %s %lld\n", "uObjBg", "imageFmt", (long long)((*(uObjBg*)mem).imageFmt));
printf("%s %s %lld\n", "uObjBg", "imageLoad", (long long)((*(uObjBg*)mem).imageLoad));
printf("%s %s %lld\n", "uObjBg", "imageFlip", (long long)((*(uObjBg*)mem).imageFlip));
printf("%s %s %lld\n", "uObjBg", "imagePal", (long long)((*(uObjBg*)mem).imagePal));
printf("%s %s %lld\n", "uObjBg", "tmemH", (long long)((*(uObjBg*)mem).tmemH));
printf("%s %s %lld\n", "uObjBg", "tmemW", (long long)((*(uObjBg*)mem).tmemW));
printf("%s %s %lld\n", "uObjBg", "tmemLoadTH", (long long)((*(uObjBg*)mem).tmemLoadTH));
printf("%s %s %lld\n", "uObjBg", "tmemLoadSH", (long long)((*(uObjBg*)mem).tmemLoadSH));
printf("%s %s %lld\n", "uObjBg", "tmemSize", (long long)((*(uObjBg*)mem).tmemSize));
printf("%s %s %lld\n", "uObjBg", "tmemSizeW", (long long)((*(uObjBg*)mem).tmemSizeW));
printf("%s %s %lld\n", "uObjScaleBg", "imageW", (long long)((*(uObjScaleBg*)mem).imageW));
printf("%s %s %lld\n", "uObjScaleBg", "imageX", (long long)((*(uObjScaleBg*)mem).imageX));
printf("%s %s %lld\n", "uObjScaleBg", "frameW", (long long)((*(uObjScaleBg*)mem).frameW));
printf("%s %s %lld\n", "uObjScaleBg", "frameX", (long long)((*(uObjScaleBg*)mem).frameX));
printf("%s %s %lld\n", "uObjScaleBg", "imageH", (long long)((*(uObjScaleBg*)mem).imageH));
printf("%s %s %lld\n", "uObjScaleBg", "imageY", (long long)((*(uObjScaleBg*)mem).imageY));
printf("%s %s %lld\n", "uObjScaleBg", "frameH", (long long)((*(uObjScaleBg*)mem).frameH));
printf("%s %s %lld\n", "uObjScaleBg", "frameY", (long long)((*(uObjScaleBg*)mem).frameY));
printf("%s %s %lld\n", "uObjScaleBg", "imagePtr", (long long)((*(uObjScaleBg*)mem).imagePtr));
printf("%s %s %lld\n", "uObjScaleBg", "imageSiz", (long long)((*(uObjScaleBg*)mem).imageSiz));
printf("%s %s %lld\n", "uObjScaleBg", "imageFmt", (long long)((*(uObjScaleBg*)mem).imageFmt));
printf("%s %s %lld\n", "uObjScaleBg", "imageLoad", (long long)((*(uObjScaleBg*)mem).imageLoad));
printf("%s %s %lld\n", "uObjScaleBg", "imageFlip", (long long)((*(uObjScaleBg*)mem).imageFlip));
printf("%s %s %lld\n", "uObjScaleBg", "imagePal", (long long)((*(uObjScaleBg*)mem).imagePal));
printf("%s %s %lld\n", "uObjScaleBg", "scaleH", (long long)((*(uObjScaleBg*)mem).scaleH));
printf("%s %s %lld\n", "uObjScaleBg", "scaleW", (long long)((*(uObjScaleBg*)mem).scaleW));
printf("%s %s %lld\n", "uObjScaleBg", "imageYorig", (long long)((*(uObjScaleBg*)mem).imageYorig));
printf("%s %s %lld\n", "SpriteStruct", "SourceImagePointer", (long long)((*(SpriteStruct*)mem).SourceImagePointer));
printf("%s %s %lld\n", "SpriteStruct", "TlutPointer", (long long)((*(SpriteStruct*)mem).TlutPointer));
printf("%s %s %lld\n", "SpriteStruct", "SubImageWidth", (long long)((*(SpriteStruct*)mem).SubImageWidth));
printf("%s %s %lld\n", "SpriteStruct", "Stride", (long long)((*(SpriteStruct*)mem).Stride));
printf("%s %s %lld\n", "SpriteStruct", "SourceImageBitSize", (long long)((*(SpriteStruct*)mem).SourceImageBitSize));
printf("%s %s %lld\n", "SpriteStruct", "SourceImageType", (long long)((*(SpriteStruct*)mem).SourceImageType));
printf("%s %s %lld\n", "SpriteStruct", "SubImageHeight", (long long)((*(SpriteStruct*)mem).SubImageHeight));
printf("%s %s %lld\n", "SpriteStruct", "SourceImageOffsetT", (long long)((*(SpriteStruct*)mem).SourceImageOffsetT));
printf("%s %s %lld\n", "SpriteStruct", "SourceImageOffsetS", (long long)((*(SpriteStruct*)mem).SourceImageOffsetS));
printf("%s %s %lld\n", "RDP_OtherMode", "alpha_compare", (long long)((*(RDP_OtherMode*)mem).alpha_compare));
printf("%s %s %lld\n", "RDP_OtherMode", "depth_source", (long long)((*(RDP_OtherMode*)mem).depth_source));
printf("%s %s %lld\n", "RDP_OtherMode", "aa_en", (long long)((*(RDP_OtherMode*)mem).aa_en));
printf("%s %s %lld\n", "RDP_OtherMode", "z_cmp", (long long)((*(RDP_OtherMode*)mem).z_cmp));
printf("%s %s %lld\n", "RDP_OtherMode", "z_upd", (long long)((*(RDP_OtherMode*)mem).z_upd));
printf("%s %s %lld\n", "RDP_OtherMode", "im_rd", (long long)((*(RDP_OtherMode*)mem).im_rd));
printf("%s %s %lld\n", "RDP_OtherMode", "clr_on_cvg", (long long)((*(RDP_OtherMode*)mem).clr_on_cvg));
printf("%s %s %lld\n", "RDP_OtherMode", "cvg_dst", (long long)((*(RDP_OtherMode*)mem).cvg_dst));
printf("%s %s %lld\n", "RDP_OtherMode", "zmode", (long long)((*(RDP_OtherMode*)mem).zmode));
printf("%s %s %lld\n", "RDP_OtherMode", "cvg_x_alpha", (long long)((*(RDP_OtherMode*)mem).cvg_x_alpha));
printf("%s %s %lld\n", "RDP_OtherMode", "alpha_cvg_sel", (long long)((*(RDP_OtherMode*)mem).alpha_cvg_sel));
printf("%s %s %lld\n", "RDP_OtherMode", "force_bl", (long long)((*(RDP_OtherMode*)mem).force_bl));
printf("%s %s %lld\n", "RDP_OtherMode", "tex_edge", (long long)((*(RDP_OtherMode*)mem).tex_edge));
printf("%s %s %lld\n", "RDP_OtherMode", "blender", (long long)((*(RDP_OtherMode*)mem).blender));
printf("%s %s %lld\n", "RDP_OtherMode", "blend_mask", (long long)((*(RDP_OtherMode*)mem).blend_mask));
printf("%s %s %lld\n", "RDP_OtherMode", "alpha_dither", (long long)((*(RDP_OtherMode*)mem).alpha_dither));
printf("%s %s %lld\n", "RDP_OtherMode", "rgb_dither", (long long)((*(RDP_OtherMode*)mem).rgb_dither));
printf("%s %s %lld\n", "RDP_OtherMode", "key_en", (long long)((*(RDP_OtherMode*)mem).key_en));
printf("%s %s %lld\n", "RDP_OtherMode", "text_conv", (long long)((*(RDP_OtherMode*)mem).text_conv));
printf("%s %s %lld\n", "RDP_OtherMode", "text_filt", (long long)((*(RDP_OtherMode*)mem).text_filt));
printf("%s %s %lld\n", "RDP_OtherMode", "text_tlut", (long long)((*(RDP_OtherMode*)mem).text_tlut));
printf("%s %s %lld\n", "RDP_OtherMode", "text_lod", (long long)((*(RDP_OtherMode*)mem).text_lod));
printf("%s %s %lld\n", "RDP_OtherMode", "text_sharpen", (long long)((*(RDP_OtherMode*)mem).text_sharpen));
printf("%s %s %lld\n", "RDP_OtherMode", "text_detail", (long long)((*(RDP_OtherMode*)mem).text_detail));
printf("%s %s %lld\n", "RDP_OtherMode", "text_persp", (long long)((*(RDP_OtherMode*)mem).text_persp));
printf("%s %s %lld\n", "RDP_OtherMode", "cycle_type", (long long)((*(RDP_OtherMode*)mem).cycle_type));
printf("%s %s %lld\n", "RDP_OtherMode", "reserved", (long long)((*(RDP_OtherMode*)mem).reserved));
printf("%s %s %lld\n", "RDP_OtherMode", "atomic_prim", (long long)((*(RDP_OtherMode*)mem).atomic_prim));
printf("%s %s %lld\n", "RDP_OtherMode", "pad", (long long)((*(RDP_OtherMode*)mem).pad));
printf("%s %s %lld\n", "RDP_OtherMode", "_u32[0]", (long long)((*(RDP_OtherMode*)mem)._u32[0]));
printf("%s %s %lld\n", "RDP_OtherMode", "_u32[1]", (long long)((*(RDP_OtherMode*)mem)._u32[1]));
printf("%s %s %lld\n", "RDP_BlenderSetting", "c2_m2b", (long long)(({ static unsigned short b16[2]; b16[0] = (unsigned short)mem[1]; (*(RDP_BlenderSetting*)b16).c2_m2b; })));
printf("%s %s %lld\n", "RDP_BlenderSetting", "c1_m2b", (long long)(({ static unsigned short b16[2]; b16[0] = (unsigned short)mem[1]; (*(RDP_BlenderSetting*)b16).c1_m2b; })));
printf("%s %s %lld\n", "RDP_BlenderSetting", "c2_m2a", (long long)(({ static unsigned short b16[2]; b16[0] = (unsigned short)mem[1]; (*(RDP_BlenderSetting*)b16).c2_m2a; })));
printf("%s %s %lld\n", "RDP_BlenderSetting", "c1_m2a", (long long)(({ static unsigned short b16[2]; b16[0] = (unsigned short)mem[1]; (*(RDP_BlenderSetting*)b16).c1_m2a; })));
printf("%s %s %lld\n", "RDP_BlenderSetting", "c2_m1b", (long long)(({ static unsigned short b16[2]; b16[0] = (unsigned short)mem[1]; (*(RDP_BlenderSetting*)b16).c2_m1b; })));
printf("%s %s %lld\n", "RDP_BlenderSetting", "c1_m1b", (long long)(({ static unsigned short b16[2]; b16[0] = (unsigned short)mem[1]; (*(RDP_BlenderSetting*)b16).c1_m1b; })));
printf("%s %s %lld\n", "RDP_BlenderSetting", "c2_m1a", (long long)(({ static unsigned short b16[2]; b16[0] = (unsigned short)mem[1]; (*(RDP_BlenderSetting*)b16).c2_m1a; })));
printf("%s %s %lld\n", "RDP_BlenderSetting", "c1_m1a", (long long)(({ static unsigned short b16[2]; b16[0] = (unsigned short)mem[1]; (*(RDP_BlenderSetting*)b16).c1_m1a; })));
printf("%s %s %lld\n", "PuzzleMasterSprite", "SourceImagePointer", (long long)((*(PuzzleMasterSprite*)mem).SourceImagePointer));
printf("%s %s %lld\n", "PuzzleMasterSprite", "TlutPointer", (long long)((*(PuzzleMasterSprite*)mem).TlutPointer));
printf("%s %s %lld\n", "PuzzleMasterSprite", "SubImageWidth", (long long)((*(PuzzleMasterSprite*)mem).SubImageWidth));
printf("%s %s %lld\n", "PuzzleMasterSprite", "Stride", (long long)((*(PuzzleMasterSprite*)mem).Stride));
printf("%s %s %lld\n", "PuzzleMasterSprite", "SourceImageBitSize", (long long)((*(PuzzleMasterSprite*)mem).SourceImageBitSize));
printf("%s %s %lld\n", "PuzzleMasterSprite", "SourceImageType", (long long)((*(PuzzleMasterSprite*)mem).SourceImageType));
printf("%s %s %lld\n", "PuzzleMasterSprite", "SubImageHeight", (long long)((*(PuzzleMasterSprite*)mem).SubImageHeight));
printf("%s %s %lld\n", "PuzzleMasterSprite", "scaleY", (long long)((*(PuzzleMasterSprite*)mem).scaleY));
printf("%s %s %lld\n", "PuzzleMasterSprite", "scaleX", (long long)((*(PuzzleMasterSprite*)mem).scaleX));
printf("%s %s %lld\n", "PuzzleMasterSprite", "SourceImageOffsetS", (long long)((*(PuzzleMasterSprite*)mem).SourceImageOffsetS));
printf("%s %s %lld\n", "PuzzleMasterSprite", "px", (long long)((*(PuzzleMasterSprite*)mem).px));
printf("%s %s %lld\n", "PuzzleMasterSprite", "SourceImageOffsetT", (long long)((*(PuzzleMasterSprite*)mem).SourceImageOffsetT));
printf("%s %s %lld\n", "PuzzleMasterSprite", "py", (long long)((*(PuzzleMasterSprite*)mem).py));
printf("%s %s %lld\n", "FiddledVtx", "y", (long long)((*(FiddledVtx*)mem).y));
printf("%s %s %lld\n", "FiddledVtx", "x", (long long)((*(FiddledVtx*)mem).x));
printf("%s %s %lld\n", "FiddledVtx", "flag", (long long)((*(FiddledVtx*)mem).flag));
printf("%s %s %lld\n", "FiddledVtx", "z", (long long)((*(FiddledVtx*)mem).z));
printf("%s %s %lld\n", "FiddledVtx", "tv", (long long)((*(FiddledVtx*)mem).tv));
printf("%s %s %lld\n", "FiddledVtx", "tu", (long long)((*(FiddledVtx*)mem).tu));
printf("%s %s %lld\n", "FiddledVtx", "rgba.a", (long long)((*(FiddledVtx*)mem).rgba.a));
printf("%s %s %lld\n", "FiddledVtx", "rgba.b", (long long)((*(FiddledVtx*)mem).rgba.b));
printf("%s %s %lld\n", "FiddledVtx", "rgba.g", (long long)((*(FiddledVtx*)mem).rgba.g));
printf("%s %s %lld\n", "FiddledVtx", "rgba.r", (long long)((*(FiddledVtx*)mem).rgba.r));
printf("%s %s %lld\n", "FiddledVtx", "norma.na", (long long)((*(FiddledVtx*)mem).norma.na));
printf("%s %s %lld\n", "FiddledVtx", "norma.nz", (long long)((*(FiddledVtx*)mem).norma.nz));
printf("%s %s %lld\n", "FiddledVtx", "norma.ny", (long long)((*(FiddledVtx*)mem).norma.ny));
printf("%s %s %lld\n", "FiddledVtx", "norma.nx", (long long)((*(FiddledVtx*)mem).norma.nx));
printf("%s %s %lld\n", "N64VtxPD", "y", (long long)((*(N64VtxPD*)mem).y));
printf("%s %s %lld\n", "N64VtxPD", "x", (long long)((*(N64VtxPD*)mem).x));
printf("%s %s %lld\n", "N64VtxPD", "cidx", (long long)((*(N64VtxPD*)mem).cidx));
printf("%s %s %lld\n", "N64VtxPD", "z", (long long)((*(N64VtxPD*)mem).z));
printf("%s %s %lld\n", "N64VtxPD", "t", (long long)((*(N64VtxPD*)mem).t));
printf("%s %s %lld\n", "N64VtxPD", "s", (long long)((*(N64VtxPD*)mem).s));
printf("%s %s %lld\n", "TLITVERTEX", "x", (long long)(({ float f_ = (*(TLITVERTEX*)mem).x; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "TLITVERTEX", "y", (long long)(({ float f_ = (*(TLITVERTEX*)mem).y; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "TLITVERTEX", "z", (long long)(({ float f_ = (*(TLITVERTEX*)mem).z; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "TLITVERTEX", "rhw", (long long)(({ float f_ = (*(TLITVERTEX*)mem).rhw; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "TLITVERTEX", "dcDiffuse", (long long)((*(TLITVERTEX*)mem).dcDiffuse));
printf("%s %s %lld\n", "TLITVERTEX", "b", (long long)((*(TLITVERTEX*)mem).b));
printf("%s %s %lld\n", "TLITVERTEX", "g", (long long)((*(TLITVERTEX*)mem).g));
printf("%s %s %lld\n", "TLITVERTEX", "r", (long long)((*(TLITVERTEX*)mem).r));
printf("%s %s %lld\n", "TLITVERTEX", "a", (long long)((*(TLITVERTEX*)mem).a));
printf("%s %s %lld\n", "LITVERTEX", "x", (long long)(({ float f_ = (*(LITVERTEX*)mem).x; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "LITVERTEX", "y", (long long)(({ float f_ = (*(LITVERTEX*)mem).y; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "LITVERTEX", "z", (long long)(({ float f_ = (*(LITVERTEX*)mem).z; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "LITVERTEX", "rhw", (long long)(({ float f_ = (*(LITVERTEX*)mem).rhw; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "LITVERTEX", "dcDiffuse", (long long)((*(LITVERTEX*)mem).dcDiffuse));
printf("%s %s %lld\n", "LITVERTEX", "b", (long long)((*(LITVERTEX*)mem).b));
printf("%s %s %lld\n", "LITVERTEX", "g", (long long)((*(LITVERTEX*)mem).g));
printf("%s %s %lld\n", "LITVERTEX", "r", (long long)((*(LITVERTEX*)mem).r));
printf("%s %s %lld\n", "LITVERTEX", "a", (long long)((*(LITVERTEX*)mem).a));
printf("%s %s %lld\n", "EXTERNAL_VERTEX", "x", (long long)(({ float f_ = (*(EXTERNAL_VERTEX*)mem).x; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "EXTERNAL_VERTEX", "y", (long long)(({ float f_ = (*(EXTERNAL_VERTEX*)mem).y; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "EXTERNAL_VERTEX", "z", (long long)(({ float f_ = (*(EXTERNAL_VERTEX*)mem).z; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "EXTERNAL_VERTEX", "nx", (long long)(({ float f_ = (*(EXTERNAL_VERTEX*)mem).nx; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "EXTERNAL_VERTEX", "ny", (long long)(({ float f_ = (*(EXTERNAL_VERTEX*)mem).ny; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "EXTERNAL_VERTEX", "nz", (long long)(({ float f_ = (*(EXTERNAL_VERTEX*)mem).nz; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "EXTERNAL_VERTEX", "dcDiffuse", (long long)((*(EXTERNAL_VERTEX*)mem).dcDiffuse));
printf("%s %s %lld\n", "EXTERNAL_VERTEX", "b", (long long)((*(EXTERNAL_VERTEX*)mem).b));
printf("%s %s %lld\n", "EXTERNAL_VERTEX", "g", (long long)((*(EXTERNAL_VERTEX*)mem).g));
printf("%s %s %lld\n", "EXTERNAL_VERTEX", "r", (long long)((*(EXTERNAL_VERTEX*)mem).r));
printf("%s %s %lld\n", "EXTERNAL_VERTEX", "a", (long long)((*(EXTERNAL_VERTEX*)mem).a));
printf("%s %s %lld\n", "EXTERNAL_VERTEX", "u", (long long)(({ float f_ = (*(EXTERNAL_VERTEX*)mem).u; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "EXTERNAL_VERTEX", "v", (long long)(({ float f_ = (*(EXTERNAL_VERTEX*)mem).v; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "Light", "x", (long long)(({ float f_ = (*(Light*)mem).x; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "Light", "y", (long long)(({ float f_ = (*(Light*)mem).y; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "Light", "z", (long long)(({ float f_ = (*(Light*)mem).z; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "Light", "range", (long long)(({ float f_ = (*(Light*)mem).range; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "Light", "r", (long long)((*(Light*)mem).r));
printf("%s %s %lld\n", "Light", "g", (long long)((*(Light*)mem).g));
printf("%s %s %lld\n", "Light", "b", (long long)((*(Light*)mem).b));
printf("%s %s %lld\n", "Light", "a", (long long)((*(Light*)mem).a));
printf("%s %s %lld\n", "Light", "col", (long long)((*(Light*)mem).col));
printf("%s %s %lld\n", "Light", "fr", (long long)(({ float f_ = (*(Light*)mem).fr; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "Light", "fg", (long long)(({ float f_ = (*(Light*)mem).fg; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "Light", "fb", (long long)(({ float f_ = (*(Light*)mem).fb; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "Light", "fa", (long long)(({ float f_ = (*(Light*)mem).fa; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "Light", "fcolors[0]", (long long)(({ float f_ = (*(Light*)mem).fcolors[0]; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "Light", "fcolors[1]", (long long)(({ float f_ = (*(Light*)mem).fcolors[1]; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "Light", "fcolors[2]", (long long)(({ float f_ = (*(Light*)mem).fcolors[2]; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "Light", "fcolors[3]", (long long)(({ float f_ = (*(Light*)mem).fcolors[3]; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "Light", "tx", (long long)(({ float f_ = (*(Light*)mem).tx; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "Light", "ty", (long long)(({ float f_ = (*(Light*)mem).ty; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "Light", "tz", (long long)(({ float f_ = (*(Light*)mem).tz; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "Light", "tdummy", (long long)(({ float f_ = (*(Light*)mem).tdummy; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "Light", "ox", (long long)(({ float f_ = (*(Light*)mem).ox; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "Light", "oy", (long long)(({ float f_ = (*(Light*)mem).oy; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "Light", "oz", (long long)(({ float f_ = (*(Light*)mem).oz; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "Light", "odummy", (long long)(({ float f_ = (*(Light*)mem).odummy; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "RS_Vtx_XYZ", "y", (long long)((*(RS_Vtx_XYZ*)mem).y));
printf("%s %s %lld\n", "RS_Vtx_XYZ", "x", (long long)((*(RS_Vtx_XYZ*)mem).x));
printf("%s %s %lld\n", "RS_Vtx_XYZ", "flag", (long long)((*(RS_Vtx_XYZ*)mem).flag));
printf("%s %s %lld\n", "RS_Vtx_XYZ", "z", (long long)((*(RS_Vtx_XYZ*)mem).z));
printf("%s %s %lld\n", "RS_Vtx_Color", "a", (long long)((*(RS_Vtx_Color*)mem).a));
printf("%s %s %lld\n", "RS_Vtx_Color", "b", (long long)((*(RS_Vtx_Color*)mem).b));
printf("%s %s %lld\n", "RS_Vtx_Color", "g", (long long)((*(RS_Vtx_Color*)mem).g));
printf("%s %s %lld\n", "RS_Vtx_Color", "r", (long long)((*(RS_Vtx_Color*)mem).r));
printf("%s %s %lld\n", "RS_Vtx_Color", "na", (long long)((*(RS_Vtx_Color*)mem).na));
printf("%s %s %lld\n", "RS_Vtx_Color", "nz", (long long)((*(RS_Vtx_Color*)mem).nz));
printf("%s %s %lld\n", "RS_Vtx_Color", "ny", (long long)((*(RS_Vtx_Color*)mem).ny));
printf("%s %s %lld\n", "RS_Vtx_Color", "nx", (long long)((*(RS_Vtx_Color*)mem).nx));
fill(101);
printf("%s %s %lld\n", "Gwords", "w0", (long long)((*(Gwords*)mem).w0));
printf("%s %s %lld\n", "Gwords", "arg0", (long long)((*(Gwords*)mem).arg0));
printf("%s %s %lld\n", "Gwords", "cmd", (long long)((*(Gwords*)mem).cmd));
printf("%s %s %lld\n", "Gwords", "w1", (long long)((*(Gwords*)mem).w1));
printf("%s %s %lld\n", "GGBI0_Tri1", "w0", (long long)((*(GGBI0_Tri1*)mem).w0));
printf("%s %s %lld\n", "GGBI0_Tri1", "v2", (long long)((*(GGBI0_Tri1*)mem).v2));
printf("%s %s %lld\n", "GGBI0_Tri1", "v1", (long long)((*(GGBI0_Tri1*)mem).v1));
printf("%s %s %lld\n", "GGBI0_Tri1", "v0", (long long)((*(GGBI0_Tri1*)mem).v0));
printf("%s %s %lld\n", "GGBI0_Tri1", "flag", (long long)((*(GGBI0_Tri1*)mem).flag));
printf("%s %s %lld\n", "GGBI2_Tri1", "v0", (long long)((*(GGBI2_Tri1*)mem).v0));
printf("%s %s %lld\n", "GGBI2_Tri1", "v1", (long long)((*(GGBI2_Tri1*)mem).v1));
printf("%s %s %lld\n", "GGBI2_Tri1", "v2", (long long)((*(GGBI2_Tri1*)mem).v2));
printf("%s %s %lld\n", "GGBI2_Tri1", "cmd", (long long)((*(GGBI2_Tri1*)mem).cmd));
printf("%s %s %lld\n", "GGBI2_Tri1", "pad", (long long)((*(GGBI2_Tri1*)mem).pad));
printf("%s %s %lld\n", "GGBI2_Tri1", "flag", (long long)((*(GGBI2_Tri1*)mem).flag));
printf("%s %s %lld\n", "GGBI2_Tri2", "v3", (long long)((*(GGBI2_Tri2*)mem).v3));
printf("%s %s %lld\n", "GGBI2_Tri2", "v4", (long long)((*(GGBI2_Tri2*)mem).v4));
printf("%s %s %lld\n", "GGBI2_Tri2", "v5", (long long)((*(GGBI2_Tri2*)mem).v5));
printf("%s %s %lld\n", "GGBI2_Tri2", "cmd", (long long)((*(GGBI2_Tri2*)mem).cmd));
printf("%s %s %lld\n", "GGBI2_Tri2", "v0", (long long)((*(GGBI2_Tri2*)mem).v0));
printf("%s %s %lld\n", "GGBI2_Tri2", "v1", (long long)((*(GGBI2_Tri2*)mem).v1));
printf("%s %s %lld\n", "GGBI2_Tri2", "v2", (long long)((*(GGBI2_Tri2*)mem).v2));
printf("%s %s %lld\n", "GGBI2_Tri2", "flag", (long long)((*(GGBI2_Tri2*)mem).flag));
printf("%s %s %lld\n", "GGBI0_Ln3DTri2", "w0", (long long)((*(GGBI0_Ln3DTri2*)mem).w0));
printf("%s %s %lld\n", "GGBI0_Ln3DTri2", "v2", (long long)((*(GGBI0_Ln3DTri2*)mem).v2));
printf("%s %s %lld\n", "GGBI0_Ln3DTri2", "v1", (long long)((*(GGBI0_Ln3DTri2*)mem).v1));
printf("%s %s %lld\n", "GGBI0_Ln3DTri2", "v0", (long long)((*(GGBI0_Ln3DTri2*)mem).v0));
printf("%s %s %lld\n", "GGBI0_Ln3DTri2", "v3", (long long)((*(GGBI0_Ln3DTri2*)mem).v3));
printf("%s %s %lld\n", "GGBI1_Tri2", "v5", (long long)((*(GGBI1_Tri2*)mem).v5));
printf("%s %s %lld\n", "GGBI1_Tri2", "v4", (long long)((*(GGBI1_Tri2*)mem).v4));
printf("%s %s %lld\n", "GGBI1_Tri2", "v3", (long long)((*(GGBI1_Tri2*)mem).v3));
printf("%s %s %lld\n", "GGBI1_Tri2", "cmd", (long long)((*(GGBI1_Tri2*)mem).cmd));
printf("%s %s %lld\n", "GGBI1_Tri2", "v2", (long long)((*(GGBI1_Tri2*)mem).v2));
printf("%s %s %lld\n", "GGBI1_Tri2", "v1", (long long)((*(GGBI1_Tri2*)mem).v1));
printf("%s %s %lld\n", "GGBI1_Tri2", "v0", (long long)((*(GGBI1_Tri2*)mem).v0));
printf("%s %s %lld\n", "GGBI1_Tri2", "flag", (long long)((*(GGBI1_Tri2*)mem).flag));
printf("%s %s %lld\n", "GGBI2_Line3D", "v3", (long long)((*(GGBI2_Line3D*)mem).v3));
printf("%s %s %lld\n", "GGBI2_Line3D", "v4", (long long)((*(GGBI2_Line3D*)mem).v4));
printf("%s %s %lld\n", "GGBI2_Line3D", "v5", (long long)((*(GGBI2_Line3D*)mem).v5));
printf("%s %s %lld\n", "GGBI2_Line3D", "cmd", (long long)((*(GGBI2_Line3D*)mem).cmd));
printf("%s %s %lld\n", "GGBI2_Line3D", "v0", (long long)((*(GGBI2_Line3D*)mem).v0));
printf("%s %s %lld\n", "GGBI2_Line3D", "v1", (long long)((*(GGBI2_Line3D*)mem).v1));
printf("%s %s %lld\n", "GGBI2_Line3D", "v2", (long long)((*(GGBI2_Line3D*)mem).v2));
printf("%s %s %lld\n", "GGBI2_Line3D", "flag", (long long)((*(GGBI2_Line3D*)mem).flag));
printf("%s %s %lld\n", "GGBI0_Vtx", "len", (long long)((*(GGBI0_Vtx*)mem).len));
printf("%s %s %lld\n", "GGBI0_Vtx", "v0", (long long)((*(GGBI0_Vtx*)mem).v0));
printf("%s %s %lld\n", "GGBI0_Vtx", "n", (long long)((*(GGBI0_Vtx*)mem).n));
printf("%s %s %lld\n", "GGBI0_Vtx", "cmd", (long long)((*(GGBI0_Vtx*)mem).cmd));
printf("%s %s %lld\n", "GGBI0_Vtx", "addr", (long long)((*(GGBI0_Vtx*)mem).addr));
printf("%s %s %lld\n", "GGBI1_Vtx", "len", (long long)((*(GGBI1_Vtx*)mem).len));
printf("%s %s %lld\n", "GGBI1_Vtx", "n", (long long)((*(GGBI1_Vtx*)mem).n));
printf("%s %s %lld\n", "GGBI1_Vtx", "v0", (long long)((*(GGBI1_Vtx*)mem).v0));
printf("%s %s %lld\n", "GGBI1_Vtx", "cmd", (long long)((*(GGBI1_Vtx*)mem).cmd));
printf("%s %s %lld\n", "GGBI1_Vtx", "addr", (long long)((*(GGBI1_Vtx*)mem).addr));
printf("%s %s %lld\n", "GGBI2_Vtx", "vend", (long long)((*(GGBI2_Vtx*)mem).vend));
printf("%s %s %lld\n", "GGBI2_Vtx", "n", (long long)((*(GGBI2_Vtx*)mem).n));
printf("%s %s %lld\n", "GGBI2_Vtx", "cmd", (long long)((*(GGBI2_Vtx*)mem).cmd));
printf("%s %s %lld\n", "GGBI2_Vtx", "addr", (long long)((*(GGBI2_Vtx*)mem).addr));
printf("%s %s %lld\n", "GSetImg", "width", (long long)((*(GSetImg*)mem).width));
printf("%s %s %lld\n", "GSetImg", "siz", (long long)((*(GSetImg*)mem).siz));
printf("%s %s %lld\n", "GSetImg", "fmt", (long long)((*(GSetImg*)mem).fmt));
printf("%s %s %lld\n", "GSetImg", "cmd", (long long)((*(GSetImg*)mem).cmd));
printf("%s %s %lld\n", "GSetImg", "addr", (long long)((*(GSetImg*)mem).addr));
printf("%s %s %lld\n", "GSetColor", "prim_level", (long long)((*(GSetColor*)mem).prim_level));
printf("%s %s %lld\n", "GSetColor", "prim_min_level", (long long)((*(GSetColor*)mem).prim_min_level));
printf("%s %s %lld\n", "GSetColor", "pad", (long long)((*(GSetColor*)mem).pad));
printf("%s %s %lld\n", "GSetColor", "cmd", (long long)((*(GSetColor*)mem).cmd));
printf("%s %s %lld\n", "GSetColor", "color", (long long)((*(GSetColor*)mem).color));
printf("%s %s %lld\n", "GSetColor", "fillcolor", (long long)((*(GSetColor*)mem).fillcolor));
printf("%s %s %lld\n", "GSetColor", "fillcolor2", (long long)((*(GSetColor*)mem).fillcolor2));
printf("%s %s %lld\n", "GSetColor", "a", (long long)((*(GSetColor*)mem).a));
printf("%s %s %lld\n", "GSetColor", "b", (long long)((*(GSetColor*)mem).b));
printf("%s %s %lld\n", "GSetColor", "g", (long long)((*(GSetColor*)mem).g));
printf("%s %s %lld\n", "GSetColor", "r", (long long)((*(GSetColor*)mem).r));
printf("%s %s %lld\n", "GGBI0_Dlist", "param", (long long)((*(GGBI0_Dlist*)mem).param));
printf("%s %s %lld\n", "GGBI0_Dlist", "cmd", (long long)((*(GGBI0_Dlist*)mem).cmd));
printf("%s %s %lld\n", "GGBI0_Dlist", "addr", (long long)((*(GGBI0_Dlist*)mem).addr));
printf("%s %s %lld\n", "GGBI0_Matrix", "len", (long long)((*(GGBI0_Matrix*)mem).len));
printf("%s %s %lld\n", "GGBI0_Matrix", "projection", (long long)((*(GGBI0_Matrix*)mem).projection));
printf("%s %s %lld\n", "GGBI0_Matrix", "load", (long long)((*(GGBI0_Matrix*)mem).load));
printf("%s %s %lld\n", "GGBI0_Matrix", "push", (long long)((*(GGBI0_Matrix*)mem).push));
printf("%s %s %lld\n", "GGBI0_Matrix", "cmd", (long long)((*(GGBI0_Matrix*)mem).cmd));
printf("%s %s %lld\n", "GGBI0_Matrix", "addr", (long long)((*(GGBI0_Matrix*)mem).addr));
printf("%s %s %lld\n", "GGBI0_PopMatrix", "cmd", (long long)((*(GGBI0_PopMatrix*)mem).cmd));
printf("%s %s %lld\n", "GGBI0_PopMatrix", "projection", (long long)((*(GGBI0_PopMatrix*)mem).projection));
printf("%s %s %lld\n", "GGBI2_Matrix", "param", (long long)((*(GGBI2_Matrix*)mem).param));
printf("%s %s %lld\n", "GGBI2_Matrix", "len", (long long)((*(GGBI2_Matrix*)mem).len));
printf("%s %s %lld\n", "GGBI2_Matrix", "cmd", (long long)((*(GGBI2_Matrix*)mem).cmd));
printf("%s %s %lld\n", "GGBI2_Matrix", "nopush", (long long)((*(GGBI2_Matrix*)mem).nopush));
printf("%s %s %lld\n", "GGBI2_Matrix", "load", (long long)((*(GGBI2_Matrix*)mem).load));
printf("%s %s %lld\n", "GGBI2_Matrix", "projection", (long long)((*(GGBI2_Matrix*)mem).projection));
printf("%s %s %lld\n", "GGBI2_Matrix", "len2", (long long)((*(GGBI2_Matrix*)mem).len2));
printf("%s %s %lld\n", "GGBI2_Matrix", "cmd2", (long long)((*(GGBI2_Matrix*)mem).cmd2));
printf("%s %s %lld\n", "GGBI2_Matrix", "addr", (long long)((*(GGBI2_Matrix*)mem).addr));
printf("%s %s %lld\n", "GGBI0_MoveWord", "type", (long long)((*(GGBI0_MoveWord*)mem).type));
printf("%s %s %lld\n", "GGBI0_MoveWord", "offset", (long long)((*(GGBI0_MoveWord*)mem).offset));
printf("%s %s %lld\n", "GGBI0_MoveWord", "cmd", (long long)((*(GGBI0_MoveWord*)mem).cmd));
printf("%s %s %lld\n", "GGBI0_MoveWord", "value", (long long)((*(GGBI0_MoveWord*)mem).value));
printf("%s %s %lld\n", "GGBI2_MoveWord", "offset", (long long)((*(GGBI2_MoveWord*)mem).offset));
printf("%s %s %lld\n", "GGBI2_MoveWord", "type", (long long)((*(GGBI2_MoveWord*)mem).type));
printf("%s %s %lld\n", "GGBI2_MoveWord", "cmd", (long long)((*(GGBI2_MoveWord*)mem).cmd));
printf("%s %s %lld\n", "GGBI2_MoveWord", "value", (long long)((*(GGBI2_MoveWord*)mem).value));
printf("%s %s %lld\n", "GTexture", "enable_gbi0", (long long)((*(GTexture*)mem).enable_gbi0));
printf("%s %s %lld\n", "GTexture", "enable_gbi2", (long long)((*(GTexture*)mem).enable_gbi2));
printf("%s %s %lld\n", "GTexture", "tile", (long long)((*(GTexture*)mem).tile));
printf("%s %s %lld\n", "GTexture", "level", (long long)((*(GTexture*)mem).level));
printf("%s %s %lld\n", "GTexture", "cmd", (long long)((*(GTexture*)mem).cmd));
printf("%s %s %lld\n", "GTexture", "scaleT", (long long)((*(GTexture*)mem).scaleT));
printf("%s %s %lld\n", "GTexture", "scaleS", (long long)((*(GTexture*)mem).scaleS));
printf("%s %s %lld\n", "Gloadtile", "tl", (long long)((*(Gloadtile*)mem).tl));
printf("%s %s %lld\n", "Gloadtile", "sl", (long long)((*(Gloadtile*)mem).sl));
printf("%s %s %lld\n", "Gloadtile", "cmd", (long long)((*(Gloadtile*)mem).cmd));
printf("%s %s %lld\n", "Gloadtile", "th", (long long)((*(Gloadtile*)mem).th));
printf("%s %s %lld\n", "Gloadtile", "sh", (long long)((*(Gloadtile*)mem).sh));
printf("%s %s %lld\n", "Gloadtile", "tile", (long long)((*(Gloadtile*)mem).tile));
printf("%s %s %lld\n", "Gloadtile", "pad", (long long)((*(Gloadtile*)mem).pad));
printf("%s %s %lld\n", "Gsettile", "tmem", (long long)((*(Gsettile*)mem).tmem));
printf("%s %s %lld\n", "Gsettile", "line", (long long)((*(Gsettile*)mem).line));
printf("%s %s %lld\n", "Gsettile", "pad0", (long long)((*(Gsettile*)mem).pad0));
printf("%s %s %lld\n", "Gsettile", "siz", (long long)((*(Gsettile*)mem).siz));
printf("%s %s %lld\n", "Gsettile", "fmt", (long long)((*(Gsettile*)mem).fmt));
printf("%s %s %lld\n", "Gsettile", "cmd", (long long)((*(Gsettile*)mem).cmd));
printf("%s %s %lld\n", "Gsettile", "shifts", (long long)((*(Gsettile*)mem).shifts));
printf("%s %s %lld\n", "Gsettile", "masks", (long long)((*(Gsettile*)mem).masks));
printf("%s %s %lld\n", "Gsettile", "ms", (long long)((*(Gsettile*)mem).ms));
printf("%s %s %lld\n", "Gsettile", "cs", (long long)((*(Gsettile*)mem).cs));
printf("%s %s %lld\n", "Gsettile", "shiftt", (long long)((*(Gsettile*)mem).shiftt));
printf("%s %s %lld\n", "Gsettile", "maskt", (long long)((*(Gsettile*)mem).maskt));
printf("%s %s %lld\n", "Gsettile", "mt", (long long)((*(Gsettile*)mem).mt));
printf("%s %s %lld\n", "Gsettile", "ct", (long long)((*(Gsettile*)mem).ct));
printf("%s %s %lld\n", "Gsettile", "palette", (long long)((*(Gsettile*)mem).palette));
printf("%s %s %lld\n", "Gsettile", "tile", (long long)((*(Gsettile*)mem).tile));
printf("%s %s %lld\n", "Gsettile", "pad1", (long long)((*(Gsettile*)mem).pad1));
printf("%s %s %lld\n", "Gtexrect", "w0", (long long)((*(Gtexrect*)mem).w0));
printf("%s %s %lld\n", "Gtexrect", "w1", (long long)((*(Gtexrect*)mem).w1));
printf("%s %s %lld\n", "Gtexrect", "w2", (long long)((*(Gtexrect*)mem).w2));
printf("%s %s %lld\n", "Gtexrect", "w3", (long long)((*(Gtexrect*)mem).w3));
printf("%s %s %lld\n", "Gtexrect", "yl", (long long)((*(Gtexrect*)mem).yl));
printf("%s %s %lld\n", "Gtexrect", "xl", (long long)((*(Gtexrect*)mem).xl));
printf("%s %s %lld\n", "Gtexrect", "cmd", (long long)((*(Gtexrect*)mem).cmd));
printf("%s %s %lld\n", "Gtexrect", "yh", (long long)((*(Gtexrect*)mem).yh));
printf("%s %s %lld\n", "Gtexrect", "xh", (long long)((*(Gtexrect*)mem).xh));
printf("%s %s %lld\n", "Gtexrect", "tile", (long long)((*(Gtexrect*)mem).tile));
printf("%s %s %lld\n", "Gtexrect", "pad1", (long long)((*(Gtexrect*)mem).pad1));
printf("%s %s %lld\n", "Gtexrect", "t", (long long)((*(Gtexrect*)mem).t));
printf("%s %s %lld\n", "Gtexrect", "s", (long long)((*(Gtexrect*)mem).s));
printf("%s %s %lld\n", "Gtexrect", "dtdy", (long long)((*(Gtexrect*)mem).dtdy));
printf("%s %s %lld\n", "Gtexrect", "dsdx", (long long)((*(Gtexrect*)mem).dsdx));
printf("%s %s %lld\n", "uObjTxtrBlock", "type", (long long)((*(uObjTxtrBlock*)mem).type));
printf("%s %s %lld\n", "uObjTxtrBlock", "image", (long long)((*(uObjTxtrBlock*)mem).image));
printf("%s %s %lld\n", "uObjTxtrBlock", "tsize", (long long)((*(uObjTxtrBlock*)mem).tsize));
printf("%s %s %lld\n", "uObjTxtrBlock", "tmem", (long long)((*(uObjTxtrBlock*)mem).tmem));
printf("%s %s %lld\n", "uObjTxtrBlock", "sid", (long long)((*(uObjTxtrBlock*)mem).sid));
printf("%s %s %lld\n", "uObjTxtrBlock", "tline", (long long)((*(uObjTxtrBlock*)mem).tline));
printf("%s %s %lld\n", "uObjTxtrBlock", "flag", (long long)((*(uObjTxtrBlock*)mem).flag));
printf("%s %s %lld\n", "uObjTxtrBlock", "mask", (long long)((*(uObjTxtrBlock*)mem).mask));
printf("%s %s %lld\n", "uObjTxtrTile", "type", (long long)((*(uObjTxtrTile*)mem).type));
printf("%s %s %lld\n", "uObjTxtrTile", "image", (long long)((*(uObjTxtrTile*)mem).image));
printf("%s %s %lld\n", "uObjTxtrTile", "twidth", (long long)((*(uObjTxtrTile*)mem).twidth));
printf("%s %s %lld\n", "uObjTxtrTile", "tmem", (long long)((*(uObjTxtrTile*)mem).tmem));
printf("%s %s %lld\n", "uObjTxtrTile", "sid", (long long)((*(uObjTxtrTile*)mem).sid));
printf("%s %s %lld\n", "uObjTxtrTile", "theight", (long long)((*(uObjTxtrTile*)mem).theight));
printf("%s %s %lld\n", "uObjTxtrTile", "flag", (long long)((*(uObjTxtrTile*)mem).flag));
printf("%s %s %lld\n", "uObjTxtrTile", "mask", (long long)((*(uObjTxtrTile*)mem).mask));
printf("%s %s %lld\n", "uObjTxtrTLUT", "type", (long long)((*(uObjTxtrTLUT*)mem).type));
printf("%s %s %lld\n", "uObjTxtrTLUT", "image", (long long)((*(uObjTxtrTLUT*)mem).image));
printf("%s %s %lld\n", "uObjTxtrTLUT", "pnum", (long long)((*(uObjTxtrTLUT*)mem).pnum));
printf("%s %s %lld\n", "uObjTxtrTLUT", "phead", (long long)((*(uObjTxtrTLUT*)mem).phead));
printf("%s %s %lld\n", "uObjTxtrTLUT", "sid", (long long)((*(uObjTxtrTLUT*)mem).sid));
printf("%s %s %lld\n", "uObjTxtrTLUT", "zero", (long long)((*(uObjTxtrTLUT*)mem).zero));
printf("%s %s %lld\n", "uObjTxtrTLUT", "flag", (long long)((*(uObjTxtrTLUT*)mem).flag));
printf("%s %s %lld\n", "uObjTxtrTLUT", "mask", (long long)((*(uObjTxtrTLUT*)mem).mask));
printf("%s %s %lld\n", "uObjSprite", "scaleW", (long long)((*(uObjSprite*)mem).scaleW));
printf("%s %s %lld\n", "uObjSprite", "objX", (long long)((*(uObjSprite*)mem).objX));
printf("%s %s %lld\n", "uObjSprite", "imageW", (long long)((*(uObjSprite*)mem).imageW));
printf("%s %s %lld\n", "uObjSprite", "scaleH", (long long)((*(uObjSprite*)mem).scaleH));
printf("%s %s %lld\n", "uObjSprite", "objY", (long long)((*(uObjSprite*)mem).objY));
printf("%s %s %lld\n", "uObjSprite", "imageH", (long long)((*(uObjSprite*)mem).imageH));
printf("%s %s %lld\n", "uObjSprite", "imageAdrs", (long long)((*(uObjSprite*)mem).imageAdrs));
printf("%s %s %lld\n", "uObjSprite", "imageStride", (long long)((*(uObjSprite*)mem).imageStride));
printf("%s %s %lld\n", "uObjSprite", "imageFlags", (long long)((*(uObjSprite*)mem).imageFlags));
printf("%s %s %lld\n", "uObjSprite", "imagePal", (long long)((*(uObjSprite*)mem).imagePal));
printf("%s %s %lld\n", "uObjSprite", "imageSiz", (long long)((*(uObjSprite*)mem).imageSiz));
printf("%s %s %lld\n", "uObjSprite", "imageFmt", (long long)((*(uObjSprite*)mem).imageFmt));
printf("%s %s %lld\n", "uObjMtx", "A", (long long)((*(uObjMtx*)mem).A));
printf("%s %s %lld\n", "uObjMtx", "B", (long long)((*(uObjMtx*)mem).B));
printf("%s %s %lld\n", "uObjMtx", "C", (long long)((*(uObjMtx*)mem).C));
printf("%s %s %lld\n", "uObjMtx", "D", (long long)((*(uObjMtx*)mem).D));
printf("%s %s %lld\n", "uObjMtx", "Y", (long long)((*(uObjMtx*)mem).Y));
printf("%s %s %lld\n", "uObjMtx", "X", (long long)((*(uObjMtx*)mem).X));
printf("%s %s %lld\n", "uObjMtx", "BaseScaleY", (long long)((*(uObjMtx*)mem).BaseScaleY));
printf("%s %s %lld\n", "uObjMtx", "BaseScaleX", (long long)((*(uObjMtx*)mem).BaseScaleX));
printf("%s %s %lld\n", "uObjSubMtx", "Y", (long long)((*(uObjSubMtx*)mem).Y));
printf("%s %s %lld\n", "uObjSubMtx", "X", (long long)((*(uObjSubMtx*)mem).X));
printf("%s %s %lld\n", "uObjSubMtx", "BaseScaleY", (long long)((*(uObjSubMtx*)mem).BaseScaleY));
printf("%s %s %lld\n", "uObjSubMtx", "BaseScaleX", (long long)((*(uObjSubMtx*)mem).BaseScaleX));
printf("%s %s %lld\n", "uObjBg", "imageW", (long long)((*(uObjBg*)mem).imageW));
printf("%s %s %lld\n", "uObjBg", "imageX", (long long)((*(uObjBg*)mem).imageX));
printf("%s %s %lld\n", "uObjBg", "frameW", (long long)((*(uObjBg*)mem).frameW));
printf("%s %s %lld\n", "uObjBg", "frameX", (long long)((*(uObjBg*)mem).frameX));
printf("%s %s %lld\n", "uObjBg", "imageH", (long long)((*(uObjBg*)mem).imageH));
printf("%s %s %lld\n", "uObjBg", "imageY", (long long)((*(uObjBg*)mem).imageY));
printf("%s %s %lld\n", "uObjBg", "frameH", (long long)((*(uObjBg*)mem).frameH));
printf("%s %s %lld\n", "uObjBg", "frameY", (long long)((*(uObjBg*)mem).frameY));
printf("%s %s %lld\n", "uObjBg", "imagePtr", (long long)((*(uObjBg*)mem).imagePtr));
printf("%s %s %lld\n", "uObjBg", "imageSiz", (long long)((*(uObjBg*)mem).imageSiz));
printf("%s %s %lld\n", "uObjBg", "imageFmt", (long long)((*(uObjBg*)mem).imageFmt));
printf("%s %s %lld\n", "uObjBg", "imageLoad", (long long)((*(uObjBg*)mem).imageLoad));
printf("%s %s %lld\n", "uObjBg", "imageFlip", (long long)((*(uObjBg*)mem).imageFlip));
printf("%s %s %lld\n", "uObjBg", "imagePal", (long long)((*(uObjBg*)mem).imagePal));
printf("%s %s %lld\n", "uObjBg", "tmemH", (long long)((*(uObjBg*)mem).tmemH));
printf("%s %s %lld\n", "uObjBg", "tmemW", (long long)((*(uObjBg*)mem).tmemW));
printf("%s %s %lld\n", "uObjBg", "tmemLoadTH", (long long)((*(uObjBg*)mem).tmemLoadTH));
printf("%s %s %lld\n", "uObjBg", "tmemLoadSH", (long long)((*(uObjBg*)mem).tmemLoadSH));
printf("%s %s %lld\n", "uObjBg", "tmemSize", (long long)((*(uObjBg*)mem).tmemSize));
printf("%s %s %lld\n", "uObjBg", "tmemSizeW", (long long)((*(uObjBg*)mem).tmemSizeW));
printf("%s %s %lld\n", "uObjScaleBg", "imageW", (long long)((*(uObjScaleBg*)mem).imageW));
printf("%s %s %lld\n", "uObjScaleBg", "imageX", (long long)((*(uObjScaleBg*)mem).imageX));
printf("%s %s %lld\n", "uObjScaleBg", "frameW", (long long)((*(uObjScaleBg*)mem).frameW));
printf("%s %s %lld\n", "uObjScaleBg", "frameX", (long long)((*(uObjScaleBg*)mem).frameX));
printf("%s %s %lld\n", "uObjScaleBg", "imageH", (long long)((*(uObjScaleBg*)mem).imageH));
printf("%s %s %lld\n", "uObjScaleBg", "imageY", (long long)((*(uObjScaleBg*)mem).imageY));
printf("%s %s %lld\n", "uObjScaleBg", "frameH", (long long)((*(uObjScaleBg*)mem).frameH));
printf("%s %s %lld\n", "uObjScaleBg", "frameY", (long long)((*(uObjScaleBg*)mem).frameY));
printf("%s %s %lld\n", "uObjScaleBg", "imagePtr", (long long)((*(uObjScaleBg*)mem).imagePtr));
printf("%s %s %lld\n", "uObjScaleBg", "imageSiz", (long long)((*(uObjScaleBg*)mem).imageSiz));
printf("%s %s %lld\n", "uObjScaleBg", "imageFmt", (long long)((*(uObjScaleBg*)mem).imageFmt));
printf("%s %s %lld\n", "uObjScaleBg", "imageLoad", (long long)((*(uObjScaleBg*)mem).imageLoad));
printf("%s %s %lld\n", "uObjScaleBg", "imageFlip", (long long)((*(uObjScaleBg*)mem).imageFlip));
printf("%s %s %lld\n", "uObjScaleBg", "imagePal", (long long)((*(uObjScaleBg*)mem).imagePal));
printf("%s %s %lld\n", "uObjScaleBg", "scaleH", (long long)((*(uObjScaleBg*)mem).scaleH));
printf("%s %s %lld\n", "uObjScaleBg", "scaleW", (long long)((*(uObjScaleBg*)mem).scaleW));
printf("%s %s %lld\n", "uObjScaleBg", "imageYorig", (long long)((*(uObjScaleBg*)mem).imageYorig));
printf("%s %s %lld\n", "SpriteStruct", "SourceImagePointer", (long long)((*(SpriteStruct*)mem).SourceImagePointer));
printf("%s %s %lld\n", "SpriteStruct", "TlutPointer", (long long)((*(SpriteStruct*)mem).TlutPointer));
printf("%s %s %lld\n", "SpriteStruct", "SubImageWidth", (long long)((*(SpriteStruct*)mem).SubImageWidth));
printf("%s %s %lld\n", "SpriteStruct", "Stride", (long long)((*(SpriteStruct*)mem).Stride));
printf("%s %s %lld\n", "SpriteStruct", "SourceImageBitSize", (long long)((*(SpriteStruct*)mem).SourceImageBitSize));
printf("%s %s %lld\n", "SpriteStruct", "SourceImageType", (long long)((*(SpriteStruct*)mem).SourceImageType));
printf("%s %s %lld\n", "SpriteStruct", "SubImageHeight", (long long)((*(SpriteStruct*)mem).SubImageHeight));
printf("%s %s %lld\n", "SpriteStruct", "SourceImageOffsetT", (long long)((*(SpriteStruct*)mem).SourceImageOffsetT));
printf("%s %s %lld\n", "SpriteStruct", "SourceImageOffsetS", (long long)((*(SpriteStruct*)mem).SourceImageOffsetS));
printf("%s %s %lld\n", "RDP_OtherMode", "alpha_compare", (long long)((*(RDP_OtherMode*)mem).alpha_compare));
printf("%s %s %lld\n", "RDP_OtherMode", "depth_source", (long long)((*(RDP_OtherMode*)mem).depth_source));
printf("%s %s %lld\n", "RDP_OtherMode", "aa_en", (long long)((*(RDP_OtherMode*)mem).aa_en));
printf("%s %s %lld\n", "RDP_OtherMode", "z_cmp", (long long)((*(RDP_OtherMode*)mem).z_cmp));
printf("%s %s %lld\n", "RDP_OtherMode", "z_upd", (long long)((*(RDP_OtherMode*)mem).z_upd));
printf("%s %s %lld\n", "RDP_OtherMode", "im_rd", (long long)((*(RDP_OtherMode*)mem).im_rd));
printf("%s %s %lld\n", "RDP_OtherMode", "clr_on_cvg", (long long)((*(RDP_OtherMode*)mem).clr_on_cvg));
printf("%s %s %lld\n", "RDP_OtherMode", "cvg_dst", (long long)((*(RDP_OtherMode*)mem).cvg_dst));
printf("%s %s %lld\n", "RDP_OtherMode", "zmode", (long long)((*(RDP_OtherMode*)mem).zmode));
printf("%s %s %lld\n", "RDP_OtherMode", "cvg_x_alpha", (long long)((*(RDP_OtherMode*)mem).cvg_x_alpha));
printf("%s %s %lld\n", "RDP_OtherMode", "alpha_cvg_sel", (long long)((*(RDP_OtherMode*)mem).alpha_cvg_sel));
printf("%s %s %lld\n", "RDP_OtherMode", "force_bl", (long long)((*(RDP_OtherMode*)mem).force_bl));
printf("%s %s %lld\n", "RDP_OtherMode", "tex_edge", (long long)((*(RDP_OtherMode*)mem).tex_edge));
printf("%s %s %lld\n", "RDP_OtherMode", "blender", (long long)((*(RDP_OtherMode*)mem).blender));
printf("%s %s %lld\n", "RDP_OtherMode", "blend_mask", (long long)((*(RDP_OtherMode*)mem).blend_mask));
printf("%s %s %lld\n", "RDP_OtherMode", "alpha_dither", (long long)((*(RDP_OtherMode*)mem).alpha_dither));
printf("%s %s %lld\n", "RDP_OtherMode", "rgb_dither", (long long)((*(RDP_OtherMode*)mem).rgb_dither));
printf("%s %s %lld\n", "RDP_OtherMode", "key_en", (long long)((*(RDP_OtherMode*)mem).key_en));
printf("%s %s %lld\n", "RDP_OtherMode", "text_conv", (long long)((*(RDP_OtherMode*)mem).text_conv));
printf("%s %s %lld\n", "RDP_OtherMode", "text_filt", (long long)((*(RDP_OtherMode*)mem).text_filt));
printf("%s %s %lld\n", "RDP_OtherMode", "text_tlut", (long long)((*(RDP_OtherMode*)mem).text_tlut));
printf("%s %s %lld\n", "RDP_OtherMode", "text_lod", (long long)((*(RDP_OtherMode*)mem).text_lod));
printf("%s %s %lld\n", "RDP_OtherMode", "text_sharpen", (long long)((*(RDP_OtherMode*)mem).text_sharpen));
printf("%s %s %lld\n", "RDP_OtherMode", "text_detail", (long long)((*(RDP_OtherMode*)mem).text_detail));
printf("%s %s %lld\n", "RDP_OtherMode", "text_persp", (long long)((*(RDP_OtherMode*)mem).text_persp));
printf("%s %s %lld\n", "RDP_OtherMode", "cycle_type", (long long)((*(RDP_OtherMode*)mem).cycle_type));
printf("%s %s %lld\n", "RDP_OtherMode", "reserved", (long long)((*(RDP_OtherMode*)mem).reserved));
printf("%s %s %lld\n", "RDP_OtherMode", "atomic_prim", (long long)((*(RDP_OtherMode*)mem).atomic_prim));
printf("%s %s %lld\n", "RDP_OtherMode", "pad", (long long)((*(RDP_OtherMode*)mem).pad));
printf("%s %s %lld\n", "RDP_OtherMode", "_u32[0]", (long long)((*(RDP_OtherMode*)mem)._u32[0]));
printf("%s %s %lld\n", "RDP_OtherMode", "_u32[1]", (long long)((*(RDP_OtherMode*)mem)._u32[1]));
printf("%s %s %lld\n", "RDP_BlenderSetting", "c2_m2b", (long long)(({ static unsigned short b16[2]; b16[0] = (unsigned short)mem[1]; (*(RDP_BlenderSetting*)b16).c2_m2b; })));
printf("%s %s %lld\n", "RDP_BlenderSetting", "c1_m2b", (long long)(({ static unsigned short b16[2]; b16[0] = (unsigned short)mem[1]; (*(RDP_BlenderSetting*)b16).c1_m2b; })));
printf("%s %s %lld\n", "RDP_BlenderSetting", "c2_m2a", (long long)(({ static unsigned short b16[2]; b16[0] = (unsigned short)mem[1]; (*(RDP_BlenderSetting*)b16).c2_m2a; })));
printf("%s %s %lld\n", "RDP_BlenderSetting", "c1_m2a", (long long)(({ static unsigned short b16[2]; b16[0] = (unsigned short)mem[1]; (*(RDP_BlenderSetting*)b16).c1_m2a; })));
printf("%s %s %lld\n", "RDP_BlenderSetting", "c2_m1b", (long long)(({ static unsigned short b16[2]; b16[0] = (unsigned short)mem[1]; (*(RDP_BlenderSetting*)b16).c2_m1b; })));
printf("%s %s %lld\n", "RDP_BlenderSetting", "c1_m1b", (long long)(({ static unsigned short b16[2]; b16[0] = (unsigned short)mem[1]; (*(RDP_BlenderSetting*)b16).c1_m1b; })));
printf("%s %s %lld\n", "RDP_BlenderSetting", "c2_m1a", (long long)(({ static unsigned short b16[2]; b16[0] = (unsigned short)mem[1]; (*(RDP_BlenderSetting*)b16).c2_m1a; })));
printf("%s %s %lld\n", "RDP_BlenderSetting", "c1_m1a", (long long)(({ static unsigned short b16[2]; b16[0] = (unsigned short)mem[1]; (*(RDP_BlenderSetting*)b16).c1_m1a; })));
printf("%s %s %lld\n", "PuzzleMasterSprite", "SourceImagePointer", (long long)((*(PuzzleMasterSprite*)mem).SourceImagePointer));
printf("%s %s %lld\n", "PuzzleMasterSprite", "TlutPointer", (long long)((*(PuzzleMasterSprite*)mem).TlutPointer));
printf("%s %s %lld\n", "PuzzleMasterSprite", "SubImageWidth", (long long)((*(PuzzleMasterSprite*)mem).SubImageWidth));
printf("%s %s %lld\n", "PuzzleMasterSprite", "Stride", (long long)((*(PuzzleMasterSprite*)mem).Stride));
printf("%s %s %lld\n", "PuzzleMasterSprite", "SourceImageBitSize", (long long)((*(PuzzleMasterSprite*)mem).SourceImageBitSize));
printf("%s %s %lld\n", "PuzzleMasterSprite", "SourceImageType", (long long)((*(PuzzleMasterSprite*)mem).SourceImageType));
printf("%s %s %lld\n", "PuzzleMasterSprite", "SubImageHeight", (long long)((*(PuzzleMasterSprite*)mem).SubImageHeight));
printf("%s %s %lld\n", "PuzzleMasterSprite", "scaleY", (long long)((*(PuzzleMasterSprite*)mem).scaleY));
printf("%s %s %lld\n", "PuzzleMasterSprite", "scaleX", (long long)((*(PuzzleMasterSprite*)mem).scaleX));
printf("%s %s %lld\n", "PuzzleMasterSprite", "SourceImageOffsetS", (long long)((*(PuzzleMasterSprite*)mem).SourceImageOffsetS));
printf("%s %s %lld\n", "PuzzleMasterSprite", "px", (long long)((*(PuzzleMasterSprite*)mem).px));
printf("%s %s %lld\n", "PuzzleMasterSprite", "SourceImageOffsetT", (long long)((*(PuzzleMasterSprite*)mem).SourceImageOffsetT));
printf("%s %s %lld\n", "PuzzleMasterSprite", "py", (long long)((*(PuzzleMasterSprite*)mem).py));
printf("%s %s %lld\n", "FiddledVtx", "y", (long long)((*(FiddledVtx*)mem).y));
printf("%s %s %lld\n", "FiddledVtx", "x", (long long)((*(FiddledVtx*)mem).x));
printf("%s %s %lld\n", "FiddledVtx", "flag", (long long)((*(FiddledVtx*)mem).flag));
printf("%s %s %lld\n", "FiddledVtx", "z", (long long)((*(FiddledVtx*)mem).z));
printf("%s %s %lld\n", "FiddledVtx", "tv", (long long)((*(FiddledVtx*)mem).tv));
printf("%s %s %lld\n", "FiddledVtx", "tu", (long long)((*(FiddledVtx*)mem).tu));
printf("%s %s %lld\n", "FiddledVtx", "rgba.a", (long long)((*(FiddledVtx*)mem).rgba.a));
printf("%s %s %lld\n", "FiddledVtx", "rgba.b", (long long)((*(FiddledVtx*)mem).rgba.b));
printf("%s %s %lld\n", "FiddledVtx", "rgba.g", (long long)((*(FiddledVtx*)mem).rgba.g));
printf("%s %s %lld\n", "FiddledVtx", "rgba.r", (long long)((*(FiddledVtx*)mem).rgba.r));
printf("%s %s %lld\n", "FiddledVtx", "norma.na", (long long)((*(FiddledVtx*)mem).norma.na));
printf("%s %s %lld\n", "FiddledVtx", "norma.nz", (long long)((*(FiddledVtx*)mem).norma.nz));
printf("%s %s %lld\n", "FiddledVtx", "norma.ny", (long long)((*(FiddledVtx*)mem).norma.ny));
printf("%s %s %lld\n", "FiddledVtx", "norma.nx", (long long)((*(FiddledVtx*)mem).norma.nx));
printf("%s %s %lld\n", "N64VtxPD", "y", (long long)((*(N64VtxPD*)mem).y));
printf("%s %s %lld\n", "N64VtxPD", "x", (long long)((*(N64VtxPD*)mem).x));
printf("%s %s %lld\n", "N64VtxPD", "cidx", (long long)((*(N64VtxPD*)mem).cidx));
printf("%s %s %lld\n", "N64VtxPD", "z", (long long)((*(N64VtxPD*)mem).z));
printf("%s %s %lld\n", "N64VtxPD", "t", (long long)((*(N64VtxPD*)mem).t));
printf("%s %s %lld\n", "N64VtxPD", "s", (long long)((*(N64VtxPD*)mem).s));
printf("%s %s %lld\n", "TLITVERTEX", "x", (long long)(({ float f_ = (*(TLITVERTEX*)mem).x; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "TLITVERTEX", "y", (long long)(({ float f_ = (*(TLITVERTEX*)mem).y; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "TLITVERTEX", "z", (long long)(({ float f_ = (*(TLITVERTEX*)mem).z; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "TLITVERTEX", "rhw", (long long)(({ float f_ = (*(TLITVERTEX*)mem).rhw; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "TLITVERTEX", "dcDiffuse", (long long)((*(TLITVERTEX*)mem).dcDiffuse));
printf("%s %s %lld\n", "TLITVERTEX", "b", (long long)((*(TLITVERTEX*)mem).b));
printf("%s %s %lld\n", "TLITVERTEX", "g", (long long)((*(TLITVERTEX*)mem).g));
printf("%s %s %lld\n", "TLITVERTEX", "r", (long long)((*(TLITVERTEX*)mem).r));
printf("%s %s %lld\n", "TLITVERTEX", "a", (long long)((*(TLITVERTEX*)mem).a));
printf("%s %s %lld\n", "LITVERTEX", "x", (long long)(({ float f_ = (*(LITVERTEX*)mem).x; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "LITVERTEX", "y", (long long)(({ float f_ = (*(LITVERTEX*)mem).y; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "LITVERTEX", "z", (long long)(({ float f_ = (*(LITVERTEX*)mem).z; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "LITVERTEX", "rhw", (long long)(({ float f_ = (*(LITVERTEX*)mem).rhw; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "LITVERTEX", "dcDiffuse", (long long)((*(LITVERTEX*)mem).dcDiffuse));
printf("%s %s %lld\n", "LITVERTEX", "b", (long long)((*(LITVERTEX*)mem).b));
printf("%s %s %lld\n", "LITVERTEX", "g", (long long)((*(LITVERTEX*)mem).g));
printf("%s %s %lld\n", "LITVERTEX", "r", (long long)((*(LITVERTEX*)mem).r));
printf("%s %s %lld\n", "LITVERTEX", "a", (long long)((*(LITVERTEX*)mem).a));
printf("%s %s %lld\n", "EXTERNAL_VERTEX", "x", (long long)(({ float f_ = (*(EXTERNAL_VERTEX*)mem).x; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "EXTERNAL_VERTEX", "y", (long long)(({ float f_ = (*(EXTERNAL_VERTEX*)mem).y; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "EXTERNAL_VERTEX", "z", (long long)(({ float f_ = (*(EXTERNAL_VERTEX*)mem).z; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "EXTERNAL_VERTEX", "nx", (long long)(({ float f_ = (*(EXTERNAL_VERTEX*)mem).nx; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "EXTERNAL_VERTEX", "ny", (long long)(({ float f_ = (*(EXTERNAL_VERTEX*)mem).ny; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "EXTERNAL_VERTEX", "nz", (long long)(({ float f_ = (*(EXTERNAL_VERTEX*)mem).nz; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "EXTERNAL_VERTEX", "dcDiffuse", (long long)((*(EXTERNAL_VERTEX*)mem).dcDiffuse));
printf("%s %s %lld\n", "EXTERNAL_VERTEX", "b", (long long)((*(EXTERNAL_VERTEX*)mem).b));
printf("%s %s %lld\n", "EXTERNAL_VERTEX", "g", (long long)((*(EXTERNAL_VERTEX*)mem).g));
printf("%s %s %lld\n", "EXTERNAL_VERTEX", "r", (long long)((*(EXTERNAL_VERTEX*)mem).r));
printf("%s %s %lld\n", "EXTERNAL_VERTEX", "a", (long long)((*(EXTERNAL_VERTEX*)mem).a));
printf("%s %s %lld\n", "EXTERNAL_VERTEX", "u", (long long)(({ float f_ = (*(EXTERNAL_VERTEX*)mem).u; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "EXTERNAL_VERTEX", "v", (long long)(({ float f_ = (*(EXTERNAL_VERTEX*)mem).v; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "Light", "x", (long long)(({ float f_ = (*(Light*)mem).x; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "Light", "y", (long long)(({ float f_ = (*(Light*)mem).y; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "Light", "z", (long long)(({ float f_ = (*(Light*)mem).z; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "Light", "range", (long long)(({ float f_ = (*(Light*)mem).range; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "Light", "r", (long long)((*(Light*)mem).r));
printf("%s %s %lld\n", "Light", "g", (long long)((*(Light*)mem).g));
printf("%s %s %lld\n", "Light", "b", (long long)((*(Light*)mem).b));
printf("%s %s %lld\n", "Light", "a", (long long)((*(Light*)mem).a));
printf("%s %s %lld\n", "Light", "col", (long long)((*(Light*)mem).col));
printf("%s %s %lld\n", "Light", "fr", (long long)(({ float f_ = (*(Light*)mem).fr; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "Light", "fg", (long long)(({ float f_ = (*(Light*)mem).fg; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "Light", "fb", (long long)(({ float f_ = (*(Light*)mem).fb; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "Light", "fa", (long long)(({ float f_ = (*(Light*)mem).fa; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "Light", "fcolors[0]", (long long)(({ float f_ = (*(Light*)mem).fcolors[0]; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "Light", "fcolors[1]", (long long)(({ float f_ = (*(Light*)mem).fcolors[1]; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "Light", "fcolors[2]", (long long)(({ float f_ = (*(Light*)mem).fcolors[2]; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "Light", "fcolors[3]", (long long)(({ float f_ = (*(Light*)mem).fcolors[3]; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "Light", "tx", (long long)(({ float f_ = (*(Light*)mem).tx; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "Light", "ty", (long long)(({ float f_ = (*(Light*)mem).ty; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "Light", "tz", (long long)(({ float f_ = (*(Light*)mem).tz; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "Light", "tdummy", (long long)(({ float f_ = (*(Light*)mem).tdummy; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "Light", "ox", (long long)(({ float f_ = (*(Light*)mem).ox; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "Light", "oy", (long long)(({ float f_ = (*(Light*)mem).oy; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "Light", "oz", (long long)(({ float f_ = (*(Light*)mem).oz; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "Light", "odummy", (long long)(({ float f_ = (*(Light*)mem).odummy; unsigned u_; memcpy(&u_, &f_, 4); u_; })));
printf("%s %s %lld\n", "RS_Vtx_XYZ", "y", (long long)((*(RS_Vtx_XYZ*)mem).y));
printf("%s %s %lld\n", "RS_Vtx_XYZ", "x", (long long)((*(RS_Vtx_XYZ*)mem).x));
printf("%s %s %lld\n", "RS_Vtx_XYZ", "flag", (long long)((*(RS_Vtx_XYZ*)mem).flag));
printf("%s %s %lld\n", "RS_Vtx_XYZ", "z", (long long)((*(RS_Vtx_XYZ*)mem).z));
printf("%s %s %lld\n", "RS_Vtx_Color", "a", (long long)((*(RS_Vtx_Color*)mem).a));
printf("%s %s %lld\n", "RS_Vtx_Color", "b", (long long)((*(RS_Vtx_Color*)mem).b));
printf("%s %s %lld\n", "RS_Vtx_Color", "g", (long long)((*(RS_Vtx_Color*)mem).g));
printf("%s %s %lld\n", "RS_Vtx_Color", "r", (long long)((*(RS_Vtx_Color*)mem).r));
printf("%s %s %lld\n", "RS_Vtx_Color", "na", (long long)((*(RS_Vtx_Color*)mem).na));
printf("%s %s %lld\n", "RS_Vtx_Color", "nz", (long long)((*(RS_Vtx_Color*)mem).nz));
printf("%s %s %lld\n", "RS_Vtx_Color", "ny", (long long)((*(RS_Vtx_Color*)mem).ny));
printf("%s %s %lld\n", "RS_Vtx_Color", "nx", (long long)((*(RS_Vtx_Color*)mem).nx));
return 0; }
