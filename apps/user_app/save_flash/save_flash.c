
#include "system/includes.h"
#include "syscfg_id.h"
#include "save_flash.h"
#include "../../../apps/user_app/rf433_key/rf433_key.h"
#include "../../../apps/user_app/rf433_key/rf433_learn.h"

#define FLASH_CRC_DATA 0xC5

static volatile u16 time_count_down = 0; // 存放当前的倒计时
static volatile u8 flag_is_enable_count_down = 0;
static volatile u8 flag_is_enable_to_save = 0; // 标志位，是否使能了保存

volatile save_flash_t save_data;

/**
 * @brief 上电读取 flash 中保存的灯效/电机参数
 *        长度不符或 header 无效时按首次上电处理，恢复默认参数
 */
void read_flash_device_status_init(void)
{
    int ret = 0;
    // local_irq_disable(); // 禁用中断
    ret = syscfg_read(CFG_USER_LED_LEDGTH_DATA, (u8 *)(&save_data), sizeof(save_flash_t));
    // local_irq_enable(); // 使能中断
    if (ret != sizeof(save_flash_t))
    {
        // 如果读取到的数据个数不一致
        // printf("read save info error \n");
        memset((u8 *)&save_data, 0, sizeof(save_flash_t));
    }

    if (save_data.header != FLASH_CRC_DATA) // 第一次上电
    {
        save_data.header = FLASH_CRC_DATA;
        fc_data_init();
        os_taskq_post("msg_task", 1, MSG_USER_SAVE_INFO);
        // printf("is first power on\n");

        // save_user_data_enable();
    }
    else
    {
        memcpy((u8 *)(&fc_effect), (u8 *)(&save_data.fc_save), sizeof(fc_effect_t));
#if RF_433_LEARN_ENABLE
        rf_433_addr_update(save_data.rf_433_addr); // 更新rf433遥控器的地址
#endif
        // printf("is not first power on\n");
    }

    // 每次上电，默认打开七彩灯、流星灯、电机
    fc_effect.on_off_flag = DEVICE_ON;
    fc_effect.star_on_off = DEVICE_ON;
    fc_effect.motor_on_off = DEVICE_ON;
    fc_effect.base_ins.mode = fc_effect.base_ins.last_mode;
}

// 写入flash时间倒计时
// void save_data_time_count_down(void *p)
/**
 * @brief 保存倒计时递减（周期调用）
 *        倒计时结束后置保存标志，由主循环写 flash
 */
void save_user_data_time_count_down(void)
{
    if (0 == flag_is_enable_count_down)
    {
        return;
    }

    if (time_count_down > 0)
    {
        time_count_down--;
    }

    if (0 == time_count_down)
    {
        flag_is_enable_count_down = 0;
        flag_is_enable_to_save = 1;
    }
}

// 把用户数据写到区域3
void save_user_data_area3(void)
{
    int ret = 0;

    save_data.header = FLASH_CRC_DATA; // 表示数据有效

    memcpy((u8 *)(&save_data.fc_save), (u8 *)(&fc_effect), sizeof(fc_effect_t));
#if RF_433_LEARN_ENABLE
    save_data.rf_433_addr = rf_433_addr_get();
#endif

    os_time_dly(1); // 先让出cpu，处理其他任务，防止看门狗复位
    // local_irq_disable(); // 禁用中断
    ret = syscfg_write(CFG_USER_LED_LEDGTH_DATA, (u8 *)(&save_data), sizeof(save_flash_t));
    // local_irq_enable(); // 使能中断

    flag_is_enable_to_save = 0;

    printf("save info done \n");
}

void save_user_data_enable(void)
{
    flag_is_enable_count_down = 0;
    time_count_down = DELAY_SAVE_FLASH_TIMES / 10; // DELAY_SAVE_FLASH_TIMES / 10 ms计时，实现 DELAY_SAVE_FLASH_TIMES ms延时
    flag_is_enable_count_down = 1;
}

/**
 * @brief 保存用户数据
 *          需要放到主循环执行
 *
 * @return * void
 */
void save_user_data_handle(void)
{
    if (flag_is_enable_to_save)
    {
        flag_is_enable_to_save = 0;
        save_user_data_area3();
    }
}
