#include "yl_pwm.h"

/* pwm API在yl_pwm.h中 */




/* STC8G  */
#if (STC8G == 1)

/** PWM 周期时钟数 */
uint16_t xdata PWM_Period[6];

#elif (STC8A == 1)

/** PWM 周期时钟数 */
uint16_t xdata PWM_Period;

#elif (STC8H == 1)

/** PWM 周期时钟数 */
uint16_t xdata PWM_Period[3];


#endif


