#include "pico/stdlib.h"
#include "pico/util/queue.h"
#include "hardware/pwm.h"
/* !!! PART 2 & 3 !!! */
uint s0_count = 3;
uint s3_count = 0;
uint s2_count = 4;
/* !!! MIGHT WANT TO CHANGE THIS !!! */
#define BUTTON_DEBOUNCE_DELAY 00
/* Function pointer primitive */
typedef void (*state_func_t)(void);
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
const static uint led1 = 0;
const static uint led2 = 1;
const static uint led3 = 2;
const static uint led4 = 3;
const static uint clockwise = 20;
const static uint anticlockwise = 21;
const static uint button3 = 22;
/* !!! PART 2 & 3 !!! */
/* Define event queue */
/* Last button ISR time */
unsigned long button_time = 0;
queue_t evt_queue;
void button_isr(uint gpio, uint32_t events)
{
    if ((to_ms_since_boot(get_absolute_time()) - button_time) >
        BUTTON_DEBOUNCE_DELAY)
    {
        button_time = to_ms_since_boot(get_absolute_time());
        event_t evt;
        switch (gpio)
        {
        case clockwise:
            evt = b1_evt;
            queue_try_add(&evt_queue, &evt);
            break;
        case anticlockwise:
            evt = b2_evt;
            queue_try_add(&evt_queue, &evt);
            break;
        case button3:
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
    queue_init(&evt_queue, sizeof(event_t), 10);
    /* !!! PART 2 !!! */
    /* Button setup */
    gpio_init(clockwise);
    gpio_set_dir(clockwise, GPIO_IN);
    gpio_init(anticlockwise);
    gpio_set_dir(anticlockwise, GPIO_IN);
    gpio_init(button3);
    gpio_set_dir(button3, GPIO_IN);
    gpio_set_irq_enabled_with_callback(clockwise, GPIO_IRQ_EDGE_FALL, true,
                                       &button_isr);
    gpio_set_irq_enabled(anticlockwise, GPIO_IRQ_EDGE_FALL, true);
    gpio_set_irq_enabled(button3, GPIO_IRQ_EDGE_FALL, true);
    /* !!! PART 1 !!! */
    /* LED setup */
    gpio_init(led1);
    gpio_set_dir(led1, GPIO_OUT);
    gpio_init(led2);
    gpio_set_dir(led2, GPIO_OUT);
    gpio_init(led3);
    gpio_set_dir(led3, GPIO_OUT);
    gpio_init(led4);
    gpio_set_dir(led4, GPIO_OUT);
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
    gpio_put(led1, 0);
    gpio_put(led2, 0);
    gpio_put(led3, 0);
    gpio_put(led4, 0);
}
void leds_on()
{
    /* !!! PART 2 !!! */
    gpio_put(led1, 1);
    gpio_put(led2, 1);
    gpio_put(led3, 1);
    gpio_put(led4, 1);
}
void enter_state(void)
{
    leds_off();
}
void exit_state(void)
{
    leds_off();
    s0_count = 3;
    s2_count = 4;
    s3_count = 0;
}
/* !!! PART 1 !!! */
void do_state_0(void)
{
    gpio_put(s0_count, 0);
    s0_count = (s0_count + 1) % 4;
    gpio_put(s0_count, 1);
}
const state_t state0 = {
    0,
    enter_state,
    do_state_0,
    exit_state,
    500};
bool lights_on = false;
void do_state_1(void)
{
    if (lights_on)
    {
        leds_off();
        lights_on = false;
    }
    else
    {
        leds_on();
        lights_on = true;
    }
}
const state_t state1 = {
    1,
    enter_state,
    do_state_1,
    exit_state,
    500};
/* !!! PART 1 !!! */
void do_state_2(void)
{
    gpio_put(s2_count, 0);
    s2_count = (s2_count - 1) % 4;
    gpio_put(s2_count, 1);
}
const state_t state2 = {
    2,
    enter_state,
    do_state_2,
    exit_state,
    150};
static uint slice = 0;
void enter_state_3(void)
{
    gpio_set_function(led1, GPIO_FUNC_PWM);
    slice = pwm_gpio_to_slice_num(led1);
    pwm_set_clkdiv(slice, 125.0f);
    pwm_set_wrap(slice, 255);
    pwm_set_enabled(slice, true);
}
void exit_state_3(void)
{
    pwm_set_enabled(slice, false);
    gpio_set_function(led1, GPIO_FUNC_SIO);
    gpio_set_dir(led1, GPIO_OUT);
    gpio_put(led1, 0);
}
void do_state_3(void)
{
    s3_count++;
    if (s3_count > 255)
    {
        pwm_set_gpio_level(led1, 510 - s3_count);
        if (s3_count == 510)
            s3_count = 0;
    }
    else
        pwm_set_gpio_level(led1, s3_count);
}
const state_t state3 = {
    3,
    enter_state_3,
    do_state_3,
    exit_state_3,
    5};
/* !!! PART 2 !!! */
const state_t state_table[4][4] = {
    /* b1 b2 b3 no_evt */
    /* State 0 */ {state2, state1, state3, state0},
    /* State 1 */ {state0, state2, state3, state1},
    /* State 2 */ {state1, state0, state3, state2},
    /* State 3 */ {state0, state0, state0, state3}};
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