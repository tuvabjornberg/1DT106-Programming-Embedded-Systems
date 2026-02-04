#include "pico/stdlib.h"
/* !!! PART 2 & 3 !!! */
#include "pico/util/queue.h"
#include "hardware/pwm.h"

/* !!! MIGHT WANT TO CHANGE THIS !!! */
#define BUTTON_DEBOUNCE_DELAY 50
#define EVENT_QUEUE_LENGTH 10

/* Function pointer primitive */
typedef void (*state_func_t)(void);

const static uint led_0 = 0;
const static uint led_1 = 1;
const static uint led_2 = 2;
const static uint led_3 = 3;

const static uint clockwise_btn = 20;
const static uint counter_clockwise_btn = 21;
const static uint fade_btn = 22;

typedef struct _state_t
{
    uint8_t id;
    state_func_t Enter;
    state_func_t Do;
    state_func_t Exit;
    uint32_t delay_ms;
} state_t;

typedef enum _event_t
{
    b1_evt = 0,
    b2_evt = 1,
    b3_evt = 2,
    no_evt = 3
} event_t;

/* !!! PART 2 & 3 !!! */
/* Define event queue */
queue_t evt_queue;

/* Last button ISR time */
unsigned long button_time = 0;

void button_isr(uint gpio, uint32_t events)
{
    /* !!! PART 2 !!! */
    if ((to_ms_since_boot(get_absolute_time()) - button_time) > BUTTON_DEBOUNCE_DELAY)
    {
        button_time = to_ms_since_boot(get_absolute_time());

        event_t evt;
        switch (gpio)
        {
        case clockwise_btn:
            evt = b1_evt;
            queue_try_add(&evt_queue, &evt);
            break;

        case counter_clockwise_btn:
            evt = b2_evt;
            queue_try_add(&evt_queue, &evt);
            break;

        case fade_btn:
            evt = b3_evt;
            queue_try_add(&evt_queue, &evt);
            break;
        }
    }
}

void private_init()
{
    /* !!! PART 2 !!! */
    /* Event queue setup */
    queue_init(&evt_queue, sizeof(event_t), EVENT_QUEUE_LENGTH);

    /* !!! PART 2 !!! */
    /* Button setup */
    gpio_init(clockwise_btn);
    gpio_init(counter_clockwise_btn);
    gpio_init(fade_btn);
    gpio_set_irq_enabled_with_callback(clockwise_btn, GPIO_IRQ_EDGE_FALL, true, &button_isr);
    gpio_set_irq_enabled(counter_clockwise_btn, GPIO_IRQ_EDGE_FALL, true);
    gpio_set_irq_enabled(fade_btn, GPIO_IRQ_EDGE_FALL, true);

    /* !!! PART 1 !!! */
    /* LED setup */
    gpio_init(led_0);
    gpio_init(led_1);
    gpio_init(led_2);
    gpio_init(led_3);

    gpio_set_dir(led_0, GPIO_OUT);
    gpio_set_dir(led_1, GPIO_OUT);
    gpio_set_dir(led_2, GPIO_OUT);
    gpio_set_dir(led_3, GPIO_OUT);
}

/* The next three methods are for convenience, you might want to use them. */
event_t get_event(void)
{
    /* !!!! PART 2 !!!! */
    event_t evt = no_evt;
    if (queue_try_remove(&evt_queue, &evt))
    {
        return evt;
    }
    return no_evt;
}

void leds_off()
{
    /* !!! PART 1 !!! */
    gpio_put(led_0, 0);
    gpio_put(led_1, 0);
    gpio_put(led_2, 0);
    gpio_put(led_3, 0);
}

void leds_on()
{
    /* !!! PART 2 !!! */
    gpio_put(led_0, 1);
    gpio_put(led_1, 1);
    gpio_put(led_2, 1);
    gpio_put(led_3, 1);
}

void do_state_0(void)
{
    /* !!! PART 1 !!! */
    for (int i = 0; i < 4; i++)
    {
        gpio_put(i, 1);
        sleep_ms(300);
        gpio_put(i, 0);
    }
}

void do_state_1(void)
{

    leds_on();
    // sleep_ms(200);
    // leds_off();
    // sleep_ms(200);
}

void do_state_2(void)
{
    for (int i = 3; i > -1; i--)
    {
        gpio_put(i, 1);
        sleep_ms(300);
        gpio_put(i, 0);
    }
}

// --------------------------------------------------------------------------------------
/**
 * Copyright (c) 2020 Raspberry Pi (Trading) Ltd.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
void on_pwm_wrap()
{
    static int fade = 0;
    static bool going_up = true;
    // Clear the interrupt flag that brought us here
    pwm_clear_irq(pwm_gpio_to_slice_num(led_0));

    if (going_up)
    {
        ++fade;
        if (fade > 255)
        {
            fade = 255;
            going_up = false;
        }
    }
    else
    {
        --fade;
        if (fade < 0)
        {
            fade = 0;
            going_up = true;
        }
    }
    // Square the fade value to make the LED's brightness appear more linear
    // Note this range matches with the wrap value
    pwm_set_gpio_level(led_0, fade * fade);
}

uint slice_num;
void do_state_3(void)
{
    // Tell the LED pin that the PWM is in charge of its value.
    gpio_set_function(led_0, GPIO_FUNC_PWM);
    // Figure out which slice we just connected to the LED pin
    slice_num = pwm_gpio_to_slice_num(led_0);

    // Mask our slice's IRQ output into the PWM block's single interrupt line,
    // and register our interrupt handler
    pwm_clear_irq(slice_num);
    pwm_set_irq_enabled(slice_num, true);
    irq_set_exclusive_handler(PWM_DEFAULT_IRQ_NUM(), on_pwm_wrap);
    irq_set_enabled(PWM_DEFAULT_IRQ_NUM(), true);

    // Get some sensible defaults for the slice configuration. By default, the
    // counter is allowed to wrap over its maximum range (0 to 2**16-1)
    pwm_config config = pwm_get_default_config();
    // Set divider, reduces counter clock to sysclock/this value
    pwm_config_set_clkdiv(&config, 4.f);
    // Load the configuration into our PWM slice, and set it running.
    pwm_init(slice_num, &config, true);
}
// --------------------------------------------------------------------------------------

void enter_state(void)
{
    leds_off();
}

void exit_state(void)
{
    leds_off();
}

void exit_state3(void)
{
    pwm_set_enabled(slice_num, false);
    gpio_set_function(led_0, GPIO_FUNC_SIO);
    gpio_set_dir(led_0, GPIO_OUT);
    gpio_put(led_0, 0);
}

/* !!! PART 1 !!! */
const state_t state0 = {
    0,
    enter_state,
    do_state_0,
    exit_state,
    300};

const state_t state1 = {
    1,
    enter_state,
    do_state_1,
    exit_state,
    200};

const state_t state2 = {
    2,
    enter_state,
    do_state_2,
    exit_state,
    150};

const state_t state3 = {
    3,
    enter_state,
    do_state_3,
    exit_state3,
    500};

/* !!! PART 2 !!! */
const state_t state_table[4][4] = {
    /*STATE b1     b2      b3      no_evt*/
    {/*0*/ state1, state2, state3, state0},
    {/*1*/ state2, state0, state3, state1},
    {/*2*/ state0, state1, state3, state2},
    {/*3*/ state0, state0, state0, state3}};

/* !!! ALL PARTS !!! */
int main()
{
    private_init();

    state_t current_state = state0;
    event_t evt = no_evt;

    for (;;)
    {
        current_state.Enter();
        evt = get_event();

        while (current_state.id == state_table[current_state.id][evt].id)
        {
            current_state.Do();
            sleep_ms(current_state.delay_ms);
            evt = get_event();
        }
        current_state.Exit();
        current_state = state_table[current_state.id][evt];
    }
}
