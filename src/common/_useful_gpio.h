#ifndef __PIN_MACROS__
#define __PIN_MACROS__

//  #define examples:
// STM32F411 (build flag STM32F411xE):
//      onboard LED on GPIOC pin 13, active level low,
//      key on GPIOA pin 0, active level high
// #define  LED    C, 13, L
// #define  KEY    A, 0, H
//
// on(LED);     // turn LED on
// off(LED);     // turn LED off
// cpl(LED);     // toggle LED
//
// if ( is_bit_active(KEY) )   // if key pressed
// {
//    ............
// }
//
// if ( !is_bit_active(KEY) )   // if key released
// {
//    ............
// }
//

#if defined(STM32F103xB) || defined(STM32F411xE)
    /* BSRR[15:0] sets ODR bits, BSRR[31:16] resets them. Port is a letter: A..E, H. */
    #define _setL(port,bit)         do { GPIO##port->BSRR = (1U << ((bit) + 16)); } while(0)
    #define _setH(port,bit)         do { GPIO##port->BSRR = (1U << (bit)); } while(0)
    #define _clrL(port,bit)         do { GPIO##port->BSRR = (1U << (bit)); } while(0)
    #define _clrH(port,bit)         do { GPIO##port->BSRR = (1U << ((bit) + 16)); } while(0)
    #define _bitL(port,bit)         (!(GPIO##port->IDR & (1U << (bit))))
    #define _bitH(port,bit)         ( GPIO##port->IDR & (1U << (bit)))
    #define _cpl(port,bit,val)      do { GPIO##port->ODR ^= (1U << (bit)); } while(0)
    #define _dir_out(port,bit,val)  do { GPIO##port->MODER = (GPIO##port->MODER & ~(3U << ((bit) * 2))) | (1U << ((bit) * 2)); } while(0)
    #define _dir_in(port,bit,val)   do { GPIO##port->MODER &= ~(3U << ((bit) * 2)); } while(0)
    #define _dir(port,bit,val)      ((((GPIO##port->MODER) >> ((bit) * 2)) & 3U) == 1U)
#else
#error "PIN_MACROS not defined!!!"
#endif

#if defined(_dir_out)
#define dir_out(x)              _dir_out (x)
#define dir_in(x)               _dir_in (x)
#define dir(x)                  _dir (x)
#endif

#define _set(port,bit,val)      _set##val(port,bit)
#define on(x)                   _set (x)

#define _clr(port,bit,val)      _clr##val(port,bit)
#define off(x)                  _clr (x)

#define _bit(port,bit,val)      _bit##val(port,bit)
#define is_bit_active(x)        (!! _bit (x))

#define toggle_pin(x)           _cpl (x)
#define toggle(x)               _cpl (x)

#endif  //  __PIN_MACROS__
