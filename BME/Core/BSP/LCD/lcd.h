/**
 ****************************************************************************************************
 * @file        lcd.h
 * @author      锟斤拷锟斤拷原锟斤拷锟脚讹拷(ALIENTEK)
 * @version     V1.1
 * @date        2023-03-22
 * @brief       2.8锟斤拷/3.5锟斤拷/4.3锟斤拷/7锟斤拷 TFTLCD(MCU锟斤拷) 锟斤拷锟斤拷锟斤拷锟斤拷
 *              支锟斤拷锟斤拷锟斤拷IC锟酵号帮拷锟斤拷:ILI9341/NT35310/NT35510/SSD1963/ST7789 锟斤拷
 *
 * @license     Copyright (c) 2022-2032, 锟斤拷锟斤拷锟斤拷锟斤拷锟斤拷锟斤拷锟接科硷拷锟斤拷锟睫癸拷司
 ****************************************************************************************************
 * @attention
 *
 * 实锟斤拷平台:锟斤拷锟斤拷原锟斤拷 STM32H743锟斤拷锟斤拷锟斤拷
 * 锟斤拷锟斤拷锟斤拷频:www.yuanzige.com
 * 锟斤拷锟斤拷锟斤拷坛:www.openedv.com
 * 锟斤拷司锟斤拷址:www.alientek.com
 * 锟斤拷锟斤拷锟街�:openedv.taobao.com
 *
 * 锟睫革拷说锟斤拷
 * V1.0 20230321
 * 锟斤拷一锟轿凤拷锟斤拷
 * V1.1 20230608
 * 锟斤拷锟接讹拷LTDC RGBLCD锟侥硷拷锟斤拷
 * 锟斤拷锟斤拷锟斤拷ST7796锟斤拷ILI9806 IC支锟斤拷
 *
 ****************************************************************************************************
 */

#ifndef __LCD_H
#define __LCD_H

#include "stdlib.h"
#include "./SYSTEM/sys/sys.h"


/******************************************************************************************/
/* LCD RST/WR/RD/BL/CS/RS 锟斤拷锟斤拷 锟斤拷锟斤拷 
 * LCD_D0~D15,锟斤拷锟斤拷锟斤拷锟斤拷太锟斤拷,锟酵诧拷锟斤拷锟斤拷锟斤定锟斤拷锟斤拷,直锟斤拷锟斤拷lcd_init锟斤拷锟斤拷锟睫革拷.锟斤拷锟斤拷锟斤拷锟斤拷植锟斤拷时锟斤拷,锟斤拷锟剿革拷
 * 锟斤拷6锟斤拷IO锟斤拷, 锟斤拷锟矫革拷lcd_init锟斤拷锟斤拷锟紻0~D15锟斤拷锟节碉拷IO锟斤拷.
 */

/* RESET 锟斤拷系统锟斤拷位锟脚癸拷锟斤拷 锟斤拷锟斤拷锟斤拷锟斤不锟矫讹拷锟斤拷 RESET锟斤拷锟斤拷 */
//#define LCD_RST_GPIO_PORT               GPIOx
//#define LCD_RST_GPIO_PIN                SYS_GPIO_PINx
//#define LCD_RST_GPIO_CLK_ENABLE()       do{ RCC->APB2ENR |= 1 << x; }while(0)   /* 锟斤拷锟斤拷IO锟斤拷时锟斤拷使锟斤拷 */

#define LCD_WR_GPIO_PORT                GPIOD
#define LCD_WR_GPIO_PIN                 SYS_GPIO_PIN5
#define LCD_WR_GPIO_CLK_ENABLE()        do{ RCC->AHB4ENR |= 1 << 3; }while(0)   /* 锟斤拷锟斤拷IO锟斤拷时锟斤拷使锟斤拷 */

#define LCD_RD_GPIO_PORT                GPIOD
#define LCD_RD_GPIO_PIN                 SYS_GPIO_PIN4
#define LCD_RD_GPIO_CLK_ENABLE()        do{ RCC->AHB4ENR |= 1 << 3; }while(0)   /* 锟斤拷锟斤拷IO锟斤拷时锟斤拷使锟斤拷 */

#define LCD_BL_GPIO_PORT                GPIOB
#define LCD_BL_GPIO_PIN                 SYS_GPIO_PIN5
#define LCD_BL_GPIO_CLK_ENABLE()        do{ RCC->AHB4ENR |= 1 << 1; }while(0)   /* 锟斤拷锟斤拷IO锟斤拷时锟斤拷使锟斤拷 */

/* LCD_CS(锟斤拷要锟斤拷锟斤拷LCD_FMC_NEX锟斤拷锟斤拷锟斤拷确锟斤拷IO锟斤拷) 锟斤拷 LCD_RS(锟斤拷要锟斤拷锟斤拷LCD_FMC_AX锟斤拷锟斤拷锟斤拷确锟斤拷IO锟斤拷) 锟斤拷锟斤拷 锟斤拷锟斤拷 */
#define LCD_CS_GPIO_PORT                GPIOD
#define LCD_CS_GPIO_PIN                 SYS_GPIO_PIN7
#define LCD_CS_GPIO_CLK_ENABLE()        do{ RCC->AHB4ENR |= 1 << 3; }while(0)   /* 锟斤拷锟斤拷IO锟斤拷时锟斤拷使锟斤拷 */

#define LCD_RS_GPIO_PORT                GPIOD
#define LCD_RS_GPIO_PIN                 SYS_GPIO_PIN13
#define LCD_RS_GPIO_CLK_ENABLE()        do{ RCC->AHB4ENR |= 1 << 3; }while(0)   /* 锟斤拷锟斤拷IO锟斤拷时锟斤拷使锟斤拷 */

/* FMC锟斤拷夭锟斤拷锟� 锟斤拷锟斤拷 
 * 注锟斤拷: 锟斤拷锟斤拷默锟斤拷锟斤拷通锟斤拷FMC锟斤拷1锟斤拷锟斤拷锟斤拷LCD, 锟斤拷1锟斤拷4锟斤拷片选: FMC_NE1~4
 *
 * 锟睫革拷LCD_FMC_NEX, 锟斤拷应锟斤拷LCD_CS_GPIO锟斤拷锟斤拷锟斤拷锟揭诧拷酶锟�
 * 锟睫革拷LCD_FMC_AX , 锟斤拷应锟斤拷LCD_RS_GPIO锟斤拷锟斤拷锟斤拷锟揭诧拷酶锟�
 */
#define LCD_FMC_NEX         1               /* 使锟斤拷FMC_NE1锟斤拷LCD_CS,取值锟斤拷围只锟斤拷锟斤拷: 1~4 */
#define LCD_FMC_AX          18              /* 使锟斤拷FMC_A18锟斤拷LCD_RS,取值锟斤拷围锟斤拷: 0 ~ 25 */

#define LCD_FMC_BCRX        FMC_Bank1_R->BTCR[(LCD_FMC_NEX - 1) * 2]        /* BCR锟侥达拷锟斤拷,锟斤拷锟斤拷LCD_FMC_NEX锟皆讹拷锟斤拷锟斤拷 */
#define LCD_FMC_BTRX        FMC_Bank1_R->BTCR[(LCD_FMC_NEX - 1) * 2 + 1]    /* BTR锟侥达拷锟斤拷,锟斤拷锟斤拷LCD_FMC_NEX锟皆讹拷锟斤拷锟斤拷 */
#define LCD_FMC_BWTRX       FMC_Bank1E_R->BWTR[(LCD_FMC_NEX - 1) * 2]       /* BWTR锟侥达拷锟斤拷,锟斤拷锟斤拷LCD_FMC_NEX锟皆讹拷锟斤拷锟斤拷 */

/******************************************************************************************/

/* LCD锟斤拷要锟斤拷锟斤拷锟斤拷 */
typedef struct
{
    uint16_t width;     /* LCD 锟斤拷锟斤拷 */
    uint16_t height;    /* LCD 锟竭讹拷 */
    uint16_t id;        /* LCD ID */
    uint8_t dir;        /* 锟斤拷锟斤拷锟斤拷锟斤拷锟斤拷锟斤拷锟斤拷锟狡ｏ拷0锟斤拷锟斤拷锟斤拷锟斤拷1锟斤拷锟斤拷锟斤拷锟斤拷 */
    uint16_t wramcmd;   /* 锟斤拷始写gram指锟斤拷 */
    uint16_t setxcmd;   /* 锟斤拷锟斤拷x锟斤拷锟斤拷指锟斤拷 */
    uint16_t setycmd;   /* 锟斤拷锟斤拷y锟斤拷锟斤拷指锟斤拷 */
} _lcd_dev;

/* LCD锟斤拷锟斤拷 */
extern _lcd_dev lcddev; /* 锟斤拷锟斤拷LCD锟斤拷要锟斤拷锟斤拷 */

/* LCD锟侥伙拷锟斤拷锟斤拷色锟酵憋拷锟斤拷色 */
extern uint32_t  g_point_color;     /* 默锟较猴拷色 */
extern uint32_t  g_back_color;      /* 锟斤拷锟斤拷锟斤拷色.默锟斤拷为锟斤拷色 */

/* LCD锟斤拷锟斤拷锟斤拷锟� */
#define LCD_BL(x)       sys_gpio_pin_set(LCD_BL_GPIO_PORT, LCD_BL_GPIO_PIN, x)  


/* LCD锟斤拷址锟结构锟斤拷 */
typedef struct
{
    volatile uint16_t LCD_REG;
    volatile uint16_t LCD_RAM;
} LCD_TypeDef;


/* LCD_BASE锟斤拷锟斤拷细锟斤拷锟姐方锟斤拷:
 * 锟斤拷锟斤拷一锟斤拷使锟斤拷FMC锟侥匡拷1(BANK1)锟斤拷锟斤拷锟斤拷TFTLCD液锟斤拷锟斤拷(MCU锟斤拷), 锟斤拷1锟斤拷址锟斤拷围锟杰达拷小为256MB,锟斤拷锟街筹拷4锟斤拷:
 * 锟芥储锟斤拷1(FMC_NE1)锟斤拷址锟斤拷围: 0X6000 0000 ~ 0X63FF FFFF
 * 锟芥储锟斤拷2(FMC_NE2)锟斤拷址锟斤拷围: 0X6400 0000 ~ 0X67FF FFFF
 * 锟芥储锟斤拷3(FMC_NE3)锟斤拷址锟斤拷围: 0X6800 0000 ~ 0X6BFF FFFF
 * 锟芥储锟斤拷4(FMC_NE4)锟斤拷址锟斤拷围: 0X6C00 0000 ~ 0X6FFF FFFF
 *
 * 锟斤拷锟斤拷锟斤拷要锟斤拷锟斤拷硬锟斤拷锟斤拷锟接凤拷式选锟斤拷锟斤拷实锟狡�选(锟斤拷锟斤拷LCD_CS)锟酵碉拷址锟斤拷(锟斤拷锟斤拷LCD_RS)
 * 锟斤拷锟斤拷锟斤拷使锟斤拷FMC_NE4锟斤拷锟斤拷LCD_CS, FMC_A6锟斤拷锟斤拷LCD_RS ,16位锟斤拷锟斤拷锟斤拷,锟斤拷锟姐方锟斤拷锟斤拷锟斤拷:
 * 锟斤拷锟斤拷FMC_NE4锟侥伙拷锟斤拷址为: 0X6C00 0000;     NEx锟侥伙拷址为(x=1/2/3/4): 0X6000 0000 + (0X400 0000 * (x - 1))
 * FMC_A6锟斤拷应锟斤拷址值: 2^6 * 2 = 0X80;       FMC_Ay锟斤拷应锟侥碉拷址为(y = 0 ~ 25): 2^y * 2
 *
 * LCD->LCD_REG,锟斤拷应LCD_RS = 0(LCD锟侥达拷锟斤拷); LCD->LCD_RAM,锟斤拷应LCD_RS = 1(LCD锟斤拷锟斤拷)
 * 锟斤拷 LCD->LCD_RAM锟侥碉拷址为:  0X6C00 0000 + 2^6 * 2 = 0X6C00 0080
 *    LCD->LCD_REG锟侥碉拷址锟斤拷锟斤拷为 LCD->LCD_RAM之锟斤拷锟斤拷锟斤拷锟斤拷址.
 * 锟斤拷锟斤拷锟斤拷锟斤拷使锟矫结构锟斤拷锟斤拷锟絃CD_REG 锟斤拷 LCD_RAM(REG锟斤拷前,RAM锟节猴拷,锟斤拷为16位锟斤拷锟捷匡拷锟斤拷)
 * 锟斤拷锟� 锟结构锟斤拷幕锟斤拷锟街�(LCD_BASE) = LCD_RAM - 2 = 0X6C00 0080 -2
 *
 * 锟斤拷锟斤拷通锟矫的硷拷锟姐公式为((片选锟斤拷FMC_NEx)x=1/2/3/4, (RS锟接碉拷址锟斤拷FMC_Ay)y=0~25):
 *          LCD_BASE = (0X6000 0000 + (0X400 0000 * (x - 1))) | (2^y * 2 -2)
 *          锟斤拷效锟斤拷(使锟斤拷锟斤拷位锟斤拷锟斤拷)
 *          LCD_BASE = (0X6000 0000 + (0X400 0000 * (x - 1))) | ((1 << y) * 2 -2)
 */
#define LCD_BASE        (uint32_t)((0X60000000 + (0X4000000 * (LCD_FMC_NEX - 1))) | (((1 << LCD_FMC_AX) * 2) -2))
#define LCD             ((LCD_TypeDef *) LCD_BASE)

/******************************************************************************************/
/* LCD扫锟借方锟斤拷锟斤拷锟缴� 锟斤拷锟斤拷 */

/* 扫锟借方锟斤拷锟斤拷 */
#define L2R_U2D         0           /* 锟斤拷锟斤拷锟斤拷,锟斤拷锟较碉拷锟斤拷 */
#define L2R_D2U         1           /* 锟斤拷锟斤拷锟斤拷,锟斤拷锟铰碉拷锟斤拷 */
#define R2L_U2D         2           /* 锟斤拷锟揭碉拷锟斤拷,锟斤拷锟较碉拷锟斤拷 */
#define R2L_D2U         3           /* 锟斤拷锟揭碉拷锟斤拷,锟斤拷锟铰碉拷锟斤拷 */

#define U2D_L2R         4           /* 锟斤拷锟较碉拷锟斤拷,锟斤拷锟斤拷锟斤拷 */
#define U2D_R2L         5           /* 锟斤拷锟较碉拷锟斤拷,锟斤拷锟揭碉拷锟斤拷 */
#define D2U_L2R         6           /* 锟斤拷锟铰碉拷锟斤拷,锟斤拷锟斤拷锟斤拷 */
#define D2U_R2L         7           /* 锟斤拷锟铰碉拷锟斤拷,锟斤拷锟揭碉拷锟斤拷 */

#define DFT_SCAN_DIR    L2R_U2D     /* 默锟较碉拷扫锟借方锟斤拷 */

/* 锟斤拷锟矫伙拷锟斤拷锟斤拷色 */
#define WHITE           0xFFFF      /* 锟斤拷色 */
#define BLACK           0x0000      /* 锟斤拷色 */
#define RED             0xF800      /* 锟斤拷色 */
#define GREEN           0x07E0      /* 锟斤拷色 */
#define BLUE            0x001F      /* 锟斤拷色 */ 
#define MAGENTA         0XF81F      /* 品锟斤拷色/锟较猴拷色 = BLUE + RED */
#define YELLOW          0XFFE0      /* 锟斤拷色 = GREEN + RED */
#define CYAN            0X07FF      /* 锟斤拷色 = GREEN + BLUE */  

/* 锟角筹拷锟斤拷锟斤拷色 */
#define BROWN           0XBC40      /* 锟斤拷色 */
#define BRRED           0XFC07      /* 锟截猴拷色 */
#define GRAY            0X8430      /* 锟斤拷色 */ 
#define DARKBLUE        0X01CF      /* 锟斤拷锟斤拷色 */
#define LIGHTBLUE       0X7D7C      /* 浅锟斤拷色 */ 
#define GRAYBLUE        0X5458      /* 锟斤拷锟斤拷色 */ 
#define LIGHTGREEN      0X841F      /* 浅锟斤拷色 */  
#define LGRAY           0XC618      /* 浅锟斤拷色(PANNEL),锟斤拷锟藉背锟斤拷色 */ 
#define LGRAYBLUE       0XA651      /* 浅锟斤拷锟斤拷色(锟叫硷拷锟斤拷锟缴�) */ 
#define LBBLUE          0X2B12      /* 浅锟斤拷锟斤拷色(选锟斤拷锟斤拷目锟侥凤拷色) */ 

#define DARKINDIGO        0x0510      /* 锟斤拷锟斤拷锟� */
#define VIOLET            0x93D6      /* 锟斤拷锟斤拷锟斤拷 */
#define CORAL             0xFB45      /* 锟斤拷色 */
#define WHITE_1           0xFFFE      /* 锟斤拷色 */
/******************************************************************************************/
/* SSD1963锟斤拷锟斤拷锟斤拷貌锟斤拷锟�(一锟姐不锟矫革拷) */

/* LCD锟街憋拷锟斤拷锟斤拷锟斤拷 */ 
#define SSD_HOR_RESOLUTION      800     /* LCD水平锟街憋拷锟斤拷 */ 
#define SSD_VER_RESOLUTION      480     /* LCD锟斤拷直锟街憋拷锟斤拷 */ 

/* LCD锟斤拷锟斤拷锟斤拷锟斤拷锟斤拷锟斤拷 */ 
#define SSD_HOR_PULSE_WIDTH     1       /* 水平锟斤拷锟斤拷 */ 
#define SSD_HOR_BACK_PORCH      46      /* 水平前锟斤拷 */ 
#define SSD_HOR_FRONT_PORCH     210     /* 水平锟斤拷锟斤拷 */ 

#define SSD_VER_PULSE_WIDTH     1       /* 锟斤拷直锟斤拷锟斤拷 */ 
#define SSD_VER_BACK_PORCH      23      /* 锟斤拷直前锟斤拷 */ 
#define SSD_VER_FRONT_PORCH     22      /* 锟斤拷直前锟斤拷 */ 

/* 锟斤拷锟铰硷拷锟斤拷锟斤拷锟斤拷锟斤拷锟皆讹拷锟斤拷锟斤拷 */ 
#define SSD_HT          (SSD_HOR_RESOLUTION + SSD_HOR_BACK_PORCH + SSD_HOR_FRONT_PORCH)
#define SSD_HPS         (SSD_HOR_BACK_PORCH)
#define SSD_VT          (SSD_VER_RESOLUTION + SSD_VER_BACK_PORCH + SSD_VER_FRONT_PORCH)
#define SSD_VPS         (SSD_VER_BACK_PORCH)
   
/******************************************************************************************/
/* 锟斤拷锟斤拷锟斤拷锟斤拷 */

void lcd_wr_data(volatile uint16_t data);            /* LCD写锟斤拷锟斤拷 */
void lcd_wr_regno(volatile uint16_t regno);          /* LCD写锟侥达拷锟斤拷锟斤拷锟�/锟斤拷址 */
void lcd_write_reg(uint16_t regno, uint16_t data);   /* LCD写锟侥达拷锟斤拷锟斤拷值 */


void lcd_init(void);                        /* 锟斤拷始锟斤拷LCD */ 
void lcd_display_on(void);                  /* 锟斤拷锟斤拷示 */ 
void lcd_display_off(void);                 /* 锟斤拷锟斤拷示 */
void lcd_scan_dir(uint8_t dir);             /* 锟斤拷锟斤拷锟斤拷扫锟借方锟斤拷 */ 
void lcd_display_dir(uint8_t dir);          /* 锟斤拷锟斤拷锟斤拷幕锟斤拷示锟斤拷锟斤拷 */ 
void lcd_ssd_backlight_set(uint8_t pwm);    /* SSD1963 锟斤拷锟斤拷锟斤拷锟� */ 

void lcd_write_ram_prepare(void);               /* 准锟斤拷些GRAM */ 
void lcd_set_cursor(uint16_t x, uint16_t y);    /* 锟斤拷锟矫癸拷锟� */ 
uint32_t lcd_read_point(uint16_t x, uint16_t y);/* 锟斤拷锟斤拷(32位锟斤拷色,锟斤拷锟斤拷LTDC)  */
void lcd_draw_point(uint16_t x, uint16_t y, uint32_t color);/* 锟斤拷锟斤拷(32位锟斤拷色,锟斤拷锟斤拷LTDC) */

void lcd_clear(uint16_t color);     /* LCD锟斤拷锟斤拷 */
void lcd_fill_circle(uint16_t x, uint16_t y, uint16_t r, uint16_t color);                   /* 锟斤拷锟绞碉拷锟皆� */
void lcd_draw_circle(uint16_t x0, uint16_t y0, uint8_t r, uint16_t color);                  /* 锟斤拷圆 */
void lcd_draw_hline(uint16_t x, uint16_t y, uint16_t len, uint16_t color);                  /* 锟斤拷水平锟斤拷 */
void lcd_set_window(uint16_t sx, uint16_t sy, uint16_t width, uint16_t height);             /* 锟斤拷锟矫达拷锟斤拷 */
void lcd_fill(uint16_t sx, uint16_t sy, uint16_t ex, uint16_t ey, uint32_t color);          /* 锟斤拷色锟斤拷锟斤拷锟斤拷(32位锟斤拷色,锟斤拷锟斤拷LTDC) */
void lcd_color_fill(uint16_t sx, uint16_t sy, uint16_t ex, uint16_t ey, uint16_t *color);   /* 锟斤拷色锟斤拷锟斤拷锟斤拷 */
void lcd_draw_line(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color);     /* 锟斤拷直锟斤拷 */
void lcd_draw_rectangle(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color);/* 锟斤拷锟斤拷锟斤拷 */


void lcd_show_char(uint16_t x, uint16_t y, char chr, uint8_t size, uint8_t mode, uint16_t color);
void lcd_show_num(uint16_t x, uint16_t y, uint32_t num, uint8_t len, uint8_t size, uint16_t color);
void lcd_show_xnum(uint16_t x, uint16_t y, uint32_t num, uint8_t len, uint8_t size, uint8_t mode, uint16_t color);
void lcd_show_string(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint8_t size, char *p, uint16_t color);


#endif

















