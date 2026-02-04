#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>

#define DELAY_MS0 100
#define DELAY_MS1 200
#define DELAY_MS2 300
#define DELAY_MS3 500

#define STACK_SIZE 500

#define LED0_NODE DT_ALIAS(led0)
#define LED1_NODE DT_ALIAS(led1)
#define LED2_NODE DT_ALIAS(led2)
#define LED3_NODE DT_ALIAS(led3)
#define BUTTON20_NODE DT_ALIAS(button20)

K_SEM_DEFINE(sem, 0, 1)
K_MUTEX_DEFINE(mut);

int current_led = 0; // Shared resource

const int delays[4] = {DELAY_MS0, DELAY_MS1, DELAY_MS2, DELAY_MS3};

const struct gpio_dt_spec button20 = GPIO_DT_SPEC_GET(BUTTON20_NODE, gpios);
const struct gpio_dt_spec leds[4] =
    {
        GPIO_DT_SPEC_GET(LED0_NODE, gpios),
        GPIO_DT_SPEC_GET(LED1_NODE, gpios),
        GPIO_DT_SPEC_GET(LED2_NODE, gpios),
        GPIO_DT_SPEC_GET(LED3_NODE, gpios)};

static struct gpio_callback btn_cb_data;

void blinky_task(struct gpio_dt_spec *leds, int *delay)
{
    for (int i = 0; i < 4; i++)
    {
        gpio_pin_configure_dt(&leds[i], GPIO_OUTPUT_ACTIVE);
    }

    int led;

    for (;;)
    {
        // Lock each time the current led needs to be read, safe shared data access
        k_mutex_lock(&mut, K_FOREVER);
        led = current_led;
        k_mutex_unlock(&mut);

        gpio_pin_toggle_dt(&leds[led]);
        k_msleep(delay[led]);
    }
}

void button_isr()
{
    k_sem_give(&sem);
}

void button_task(struct gpio_dt_spec *button)
{
    // ----- From https://github.com/uu-pes26/zephyr_deferred_interrupt_processing/tree/main ---
    gpio_pin_configure_dt(button, GPIO_INPUT);

    /* Registers interrupt on edge to active level */
    gpio_pin_interrupt_configure_dt(button, GPIO_INT_EDGE_TO_ACTIVE);

    /* Initializes callback struct with ISR and the pins on which ISR should trigger  */
    gpio_init_callback(&btn_cb_data, button_isr, BIT(button->pin));

    /* Adds ISR callback to the device */
    gpio_add_callback_dt(button, &btn_cb_data);

    for (;;)
    {
        /* Wait until semaphore is given by ISR (meaning button is pressed),
        take semaphore and toggle LED*/
        k_sem_take(&sem, K_FOREVER);
        // ------------------------------------------------------------------------------------

        k_mutex_lock(&mut, K_FOREVER);
        current_led = (current_led + 1) % 4;
        k_mutex_unlock(&mut);
    }
}

K_THREAD_DEFINE(button_tid, STACK_SIZE, button_task, &button20, leds, NULL, 5, 0, 0);
K_THREAD_DEFINE(blinky, STACK_SIZE, blinky_task, &leds, &delays, NULL, 5, 0, 0);
