
#include "stm32f10x.h"
#include "nn_weights.h"
#include "scaler.h"

#define TARGET_RPM 1500.0f
#define DT 0.01f

volatile float actual_rpm = 1000.0f;
volatile float pwm_duty = 0.0f;

void PWM_Init(void)
{
    RCC->APB2ENR |= (1U << 2) | (1U << 0) | (1U << 11);

    GPIOA->CRH &= ~(0xFU << 0);
    GPIOA->CRH |= (0xAU << 0);

    TIM1->CR1 = 0;
    TIM1->PSC = 71;
    TIM1->ARR = 999;
    TIM1->CCR1 = 0;

    TIM1->CCMR1 &= ~(0xFFU);
    TIM1->CCMR1 |= (6U << 4) | (1U << 3);

    TIM1->CCER |= (1U << 0);
    TIM1->BDTR |= (1U << 15);
    TIM1->CR1 |= (1U << 7);

    TIM1->EGR = 1U;
    TIM1->CR1 |= 1U;
}

void USART1_Init(void)
{
    RCC->APB2ENR |= (1U << 2) | (1U << 14);

    GPIOA->CRH &= ~(0xFU << 4);
    GPIOA->CRH |= (0xBU << 4);

    GPIOA->CRH &= ~(0xFU << 8);
    GPIOA->CRH |= (0x4U << 8);

    USART1->BRR = 0x1D4C;
    USART1->CR1 = (1U << 13) | (1U << 3) | (1U << 2);
}

// GPIOC Initialization - PC13 Digital Output
void GPIOC_Init(void)
{
    // Enable GPIOC clock
    RCC->APB2ENR |= (1U << 4);

    // Configure PC13 as General Purpose Output Push-Pull
    GPIOC->CRH &= ~(0xFU << 20);
    GPIOC->CRH |=  (0x2U << 20);

    // Initial output HIGH
    GPIOC->BSRR = (1U << 13);
}



void USART1_SendChar(char ch)
{
    while (!(USART1->SR & (1U << 7)));
    USART1->DR = ch;
}

void USART1_SendString(char *str)
{
    while (*str)
        USART1_SendChar(*str++);
}

void USART1_SendFloat(float value)
{
    unsigned int integer;
    unsigned int fraction;

    if (value < 0.0f)
    {
        USART1_SendChar('-');
        value = -value;
    }

    integer = (unsigned int)value;
    fraction = (unsigned int)((value - integer) * 10000.0f);

    USART1_SendChar('0' + (integer / 1000) % 10);
    USART1_SendChar('0' + (integer / 100) % 10);
    USART1_SendChar('0' + (integer / 10) % 10);
    USART1_SendChar('0' + integer % 10);
    USART1_SendChar('.');

    USART1_SendChar('0' + (fraction / 1000) % 10);
    USART1_SendChar('0' + (fraction / 100) % 10);
    USART1_SendChar('0' + (fraction / 10) % 10);
    USART1_SendChar('0' + fraction % 10);
}

void NN_Predict(float input[5], float output[3])
{
    float normalized[5];
    float h1[64];
    float h2[32];
    float result[3];

    int i, j;

    for (i = 0; i < 5; i++)
        normalized[i] = (input[i] - X_MEAN[i]) / X_SCALE[i];

    for (i = 0; i < 64; i++)
    {
        h1[i] = network_0_bias[i];

        for (j = 0; j < 5; j++)
            h1[i] += network_0_weight[i * 5 + j] * normalized[j];

        if (h1[i] < 0.0f)
            h1[i] = 0.0f;
    }

    for (i = 0; i < 32; i++)
    {
        h2[i] = network_2_bias[i];

        for (j = 0; j < 64; j++)
            h2[i] += network_2_weight[i * 64 + j] * h1[j];

        if (h2[i] < 0.0f)
            h2[i] = 0.0f;
    }

    for (i = 0; i < 3; i++)
    {
        result[i] = network_4_bias[i];

        for (j = 0; j < 32; j++)
            result[i] += network_4_weight[i * 32 + j] * h2[j];

        output[i] = result[i] * Y_SCALE[i] + Y_MEAN[i];
    }
}


void PID_Update(void)
{
    static float previous_error = 0.0f;
    static float integral_error = 0.0f;

    float error;
    float delta_error;
    float input[5];
    float gains[3];
    float control;

    error = TARGET_RPM - actual_rpm;

    integral_error += error * DT;

    if (integral_error > 5000.0f)
        integral_error = 5000.0f;
    if (integral_error < -5000.0f)
        integral_error = -5000.0f;

    delta_error = (error - previous_error) / DT;

    input[0] = error;
    input[1] = previous_error;
    input[2] = integral_error;
    input[3] = delta_error;
    input[4] = actual_rpm;

    NN_Predict(input, gains);

    control = gains[0] * error
            + gains[1] * integral_error
            + gains[2] * delta_error;

    /* Smaller PWM adjustment */
    pwm_duty += control * 5.0f;

    if (pwm_duty > 100.0f)
        pwm_duty = 100.0f;

    if (pwm_duty < 0.0f)
        pwm_duty = 0.0f;

    TIM1->CCR1 = (unsigned int)(pwm_duty * 10.0f);

    /* Simplified simulated motor feedback */
    actual_rpm += (TARGET_RPM - actual_rpm) * 0.05f
                + (pwm_duty - 50.0f) * 0.1f;

    if (actual_rpm < 0.0f)
        actual_rpm = 0.0f;

    previous_error = error;

    USART1_SendString("RPM: ");
    USART1_SendFloat(actual_rpm);

    USART1_SendString(" | Kp: ");
    USART1_SendFloat(gains[0]);

    USART1_SendString(" | Ki: ");
    USART1_SendFloat(gains[1]);

    USART1_SendString(" | Kd: ");
    USART1_SendFloat(gains[2]);

    USART1_SendString(" | PWM: ");
    USART1_SendFloat(pwm_duty);

    USART1_SendString("%\r\n");
}

int main(void)
{
    PWM_Init();
    USART1_Init();
    GPIOC_Init();
    USART1_SendString("\r\nAdaptive PID Started\r\n");

    while (1)
    {
        PID_Update();
		   	GPIOC->ODR ^= (1U << 13);

        for (volatile unsigned int i = 0; i < 1000000; i++);
    }
}
