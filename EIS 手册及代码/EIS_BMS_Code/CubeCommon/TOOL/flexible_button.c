/**
 * @File:    flexible_button.c
 * @Author:  MurphyZhao
 * @Date:    2018-09-29
 * 
 * Copyright (c) 2018-2019 MurphyZhao <d2014zjt@163.com>
 *               https://github.com/murphyzhao
 * All rights reserved.
 * License-Identifier: Apache-2.0
 *
 * Licensed under the Apache License, Version 2.0 (the "License"); you may
 * not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *    http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS, WITHOUT
 * WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 *
 * Change logs:
 * Date        Author       Notes
 * 2018-09-29  MurphyZhao   First add
 * 2019-08-02  MurphyZhao   Migrate code to github.com/murphyzhao account
 * 2019-12-26  MurphyZhao   Refactor code and implement multiple clicks
 * 
*/

#include "flexible_button.h"
#include "rtthread.h"

#ifndef NULL
#define NULL 0
#endif

#define EVENT_SET_AND_EXEC_CB(btn, evt)                                        \
    do                                                                         \
    {                                                                          \
        btn->event = evt;                                                      \
        if(btn->cb)                                                            \
            btn->cb((flex_button_t*)btn);                                      \
    } while(0)

/**
 * BTN_IS_PRESSED
 * 
 * 1: is pressed
 * 0: is not pressed
*/
#define BTN_IS_PRESSED(i) (g_btn_status_reg & (1 << i))

enum FLEX_BTN_STAGE
{
    FLEX_BTN_STAGE_DEFAULT = 0,
    FLEX_BTN_STAGE_FILTER = 1,
    FLEX_BTN_STAGE_FILTER_SECOND = 2,
    FLEX_BTN_STAGE_DOWN    = 3,
    FLEX_BTN_STAGE_MULTIPLE_CLICK = 4
};

typedef uint32_t btn_type_t;

static flex_button_t *btn_head = NULL;

/**
 * g_logic_level
 * 
 * The logic level of the button pressed, 
 * Each bit represents a button.
 * 
 * First registered button, the logic level of the button pressed is 
 * at the low bit of g_logic_level.
*/
btn_type_t g_logic_level = (btn_type_t)0;

/**
 * g_btn_status_reg
 * 
 * The status register of all button, each bit records the pressing state of a button.
 * 
 * First registered button, the pressing state of the button is 
 * at the low bit of g_btn_status_reg.
*/
btn_type_t g_btn_status_reg = (btn_type_t)0;

static uint8_t button_cnt = 0;

/**
 * @brief Register a user button
 * 
 * @param button: button structure instance
 * @return Number of keys that have been registered, or -1 when error
*/
int32_t flex_button_register(flex_button_t *button)
{
    flex_button_t *curr = btn_head;
    
    if (!button || (button_cnt > sizeof(btn_type_t) * 8))
    {
        return -1;
    }

    while (curr)
    {
        if(curr == button)
        {
            return -1;  /* already exist. */
        }
        curr = curr->next;
    }

    /**
     * First registered button is at the end of the 'linked list'.
     * btn_head points to the head of the 'linked list'.
    */
    button->next = btn_head;
    button->status = FLEX_BTN_STAGE_DEFAULT;
    button->event = FLEX_BTN_PRESS_NONE;
    button->scan_cnt = 0;
    button->click_cnt = 0;
    button->max_multiple_clicks_interval = MAX_MULTIPLE_CLICKS_INTERVAL;
    btn_head = button;

    /**
     * First registered button, the logic level of the button pressed is 
     * at the low bit of g_logic_level.
    */
    g_logic_level |= (button->pressed_logic_level << button_cnt);
    button_cnt ++;

    return button_cnt;
}

/**
 * @brief Read all key values in one scan cycle
 * 
 * @param void
 * @return none
*/
/**
 * @brief 在一次扫描周期内读取所有按钮的当前状态
 * 
 * @param void
 * @return 无返回值
 *
 * 主要功能：
 * - 遍历按钮链表，调用每个按钮的 usr_button_read 函数，读取按钮的物理状态（0 或 1）
 * - 将所有按钮的状态组合成一个位字段，存储在 raw_data 中
 * - 更新全局按钮状态寄存器 g_btn_status_reg，供后续处理使用
*/
static void flex_button_read(void)
{
    uint8_t i;
    flex_button_t* target;

    /* The button that was registered first, the button value is in the low position of raw_data */
	/* 首先注册的按钮，其按钮值位于 raw_data 的低位 */
    btn_type_t raw_data = 0;

	// 遍历按钮链表，从头部开始
    for(target = btn_head, i = button_cnt - 1;
        (target != NULL) && (target->usr_button_read != NULL);
        target = target->next, i--)
    {
		// 调用用户提供的读取按钮状态的函数，读取按钮的物理状态（0 或 1）
        // 将结果左移 i 位（根据按钮的位置），然后与 raw_data 做或运算，合并到 raw_data 中
        raw_data = raw_data | ((target->usr_button_read)(target) << i);
    }

	// 更新全局按钮状态寄存器 g_btn_status_reg
    // 取反 raw_data，然后与 g_logic_level 做异或运算，得到实际的按钮逻辑状态
    // 这是因为按钮的物理状态可能与逻辑状态相反（例如，低电平表示按下）
    g_btn_status_reg = (~raw_data) ^ g_logic_level;
}

/**
 * @brief Handle all key events in one scan cycle.
 *        Must be used after 'flex_button_read' API
 * 
 * @param void
 * @return Activated button count
*/
/**
 * @brief 在一次扫描周期内处理所有按钮的事件逻辑
 *        必须在调用 'flex_button_read' 之后使用，以确保按钮状态是最新的
 * 
 * @param void
 * @return 活动（状态不为默认阶段）的按钮数量，供用户参考
 *
 * 主要功能：
 * - 遍历按钮链表，针对每个按钮，根据其状态和扫描计数器，处理不同的事件逻辑
 * - 使用状态机来管理按钮的不同状态，包括默认、按下、多击等
 * - 根据扫描计数器和配置的时间阈值，判断按钮的事件（短按、长按、双击等）
 * - 触发相应的事件回调函数，供用户处理按钮事件
*/
static uint8_t flex_button_process(void)
{
    uint8_t i;
    uint8_t active_btn_cnt = 0;
    flex_button_t* target;
    
	//此处计算按下时长，防止扫描时间溢出
    for (target = btn_head, i = button_cnt - 1; target != NULL; target = target->next, i--)
    {
        if (target->status > FLEX_BTN_STAGE_DEFAULT)
        {
			//非默认状态下，扫描计数增加
            target->scan_cnt ++;
			//防止扫描计数器溢出,若超过最大值则重置为长按保持开始的时间
            if (target->scan_cnt >= ((1 << (sizeof(target->scan_cnt) * 8)) - 1))
            {
                target->scan_cnt = target->long_hold_start_tick;
            }
        }

        switch (target->status)
        {
       
        case FLEX_BTN_STAGE_DEFAULT:
            if (BTN_IS_PRESSED(i))
            {
                target->status = FLEX_BTN_STAGE_FILTER;
            }
            else
            {
                target->event = FLEX_BTN_PRESS_NONE;
            }
            break;
           
        // 一次过滤
        case FLEX_BTN_STAGE_FILTER:
            if (BTN_IS_PRESSED(i))
            {
                target->status = FLEX_BTN_STAGE_FILTER_SECOND;
            }
            else
            {
                target->event = FLEX_BTN_PRESS_NONE;
				target->status = FLEX_BTN_STAGE_DEFAULT;
            }
            break;
        
		 // 二次过滤
        case FLEX_BTN_STAGE_FILTER_SECOND:
            if (BTN_IS_PRESSED(i))
            {
                target->scan_cnt = 0;
                target->click_cnt = 0;

				 // 触发按钮按下事件，执行回调函数
                EVENT_SET_AND_EXEC_CB(target, FLEX_BTN_PRESS_DOWN);

                /* swtich to button down stage */
				/* 切换到按钮按下阶段，准备处理按下后的逻辑 */
                target->status = FLEX_BTN_STAGE_DOWN;
            }
            else
            {
                target->event = FLEX_BTN_PRESS_NONE;
				target->status = FLEX_BTN_STAGE_DEFAULT;
            }
            break;

        case FLEX_BTN_STAGE_DOWN: /* stage: button down */
            if (BTN_IS_PRESSED(i)) /* is pressed  如果按钮仍然被按下 */
            {
				/* 如果存在多次点击，进入多击处理逻辑 */
                if (target->click_cnt > 0) /* multiple click */
                {
					/* 如果扫描计数器超过了多击最大间隔，认为多击结束
                    触发相应的点击次数事件（单击、双击、重复点击）*/
                    if (target->scan_cnt > target->max_multiple_clicks_interval)
                    {
						// 如果点击次数小于重复点击的阈值,就产生使用实际次数对应的事件，否则，产生重复点击事件
                        EVENT_SET_AND_EXEC_CB(target, 
                            target->click_cnt < FLEX_BTN_PRESS_REPEAT_CLICK ? 
                                target->click_cnt :
                                FLEX_BTN_PRESS_REPEAT_CLICK);

                        /* swtich to button down stage */
						/* 切换回按钮按下阶段，重置计数器，准备下一次处理 */
                        target->status = FLEX_BTN_STAGE_DOWN;
                        target->scan_cnt = 0;
                        target->click_cnt = 0;
                    }
                }
                else if (target->scan_cnt >= target->long_hold_start_tick)
                {
                    if (target->event != FLEX_BTN_PRESS_LONG_HOLD)
                    {
						// 如果扫描计数器达到长按保持的阈值，且事件尚未触发，触发长按保持事件
                        EVENT_SET_AND_EXEC_CB(target, FLEX_BTN_PRESS_LONG_HOLD);
                    }
                }
                else if (target->scan_cnt >= target->long_press_start_tick)
                {
                    if (target->event != FLEX_BTN_PRESS_LONG_START)
                    {
						// 如果扫描计数器达到长按的阈值，且事件尚未触发，触发长按开始事件
                        EVENT_SET_AND_EXEC_CB(target, FLEX_BTN_PRESS_LONG_START);
                    }
                }
                else if (target->scan_cnt >= target->short_press_start_tick)
                {
                    if (target->event != FLEX_BTN_PRESS_SHORT_START)
                    {
						// 如果扫描计数器达到短按的阈值，且事件尚未触发，触发短按开始事件
                        EVENT_SET_AND_EXEC_CB(target, FLEX_BTN_PRESS_SHORT_START);
                    }
                }
            }
            else /* button up *//* 按钮已松开，处理松开后的逻辑 */
            {
                if (target->scan_cnt >= target->long_hold_start_tick)
                {
					// 如果扫描计数器达到长按保持的阈值，触发长按保持松开事件
                    EVENT_SET_AND_EXEC_CB(target, FLEX_BTN_PRESS_LONG_HOLD_UP);
					// 切换回默认阶段，准备下一次按键处理
                    target->status = FLEX_BTN_STAGE_DEFAULT;
                }
                else if (target->scan_cnt >= target->long_press_start_tick)
                {
					// 如果扫描计数器达到长按的阈值，触发长按松开事件
                    EVENT_SET_AND_EXEC_CB(target, FLEX_BTN_PRESS_LONG_UP);
                    target->status = FLEX_BTN_STAGE_DEFAULT;
                }
                else if (target->scan_cnt >= target->short_press_start_tick)
                {
					// 如果扫描计数器达到短按的阈值，触发短按松开事件
                    EVENT_SET_AND_EXEC_CB(target, FLEX_BTN_PRESS_SHORT_UP);
                    target->status = FLEX_BTN_STAGE_DEFAULT;
                }
                else
                {
                    /* swtich to multiple click stage */
					/* 未达到任何阈值，认为是一次点击，切换到多击阶段 */
                    target->status = FLEX_BTN_STAGE_MULTIPLE_CLICK;
                    target->click_cnt ++;
                }
            }
            break;

        case FLEX_BTN_STAGE_MULTIPLE_CLICK: /* stage: multiple click */
            if (BTN_IS_PRESSED(i)) /* is pressed */ /* 如果按钮再次被按下 */
            {
                /* swtich to button down stage */
				/* 切换回按钮按下阶段，准备处理新的按下事件 */
                target->status = FLEX_BTN_STAGE_DOWN;
                target->scan_cnt = 0;
            }
            else
            {
				// 如果扫描计数器超过了多击最大间隔，认为多击结束
                // 触发相应的点击次数事件
                if (target->scan_cnt > target->max_multiple_clicks_interval)
                {
                    EVENT_SET_AND_EXEC_CB(target, 
                        target->click_cnt < FLEX_BTN_PRESS_REPEAT_CLICK ? 
                            target->click_cnt :
                            FLEX_BTN_PRESS_REPEAT_CLICK);

                    /* swtich to default stage */
					/* 切换回默认阶段，准备下一次按键处理 */
                    target->status = FLEX_BTN_STAGE_DEFAULT;
                }
            }
            break;
        }
        
        if (target->status > FLEX_BTN_STAGE_DEFAULT)
        {
			// 如果按钮处于非默认阶段，增加活动按钮计数器
            active_btn_cnt ++;
        }
    }
    // 返回活动按钮的数量，供用户参考
    return active_btn_cnt;
}

/**
 * flex_button_event_read
 * 
 * @brief Get the button event of the specified button.
 * 
 * @param button: button structure instance
 * @return button event
*/
flex_button_event_t flex_button_event_read(flex_button_t* button)
{
    return (flex_button_event_t)(button->event);
}


/**
 * @brief 开始按钮扫描，需要在指定周期内循环调用，例如在定时器或主循环中调用
 *        采样周期建议为 5 - 20ms，根据系统实际情况调整
 *		  Start key scan.
 *        Need to be called cyclically within the specified period.
 *        Sample cycle: 5 - 20ms
 * 
 * @param void
 * @return 活动（状态不为默认阶段）的按钮数量，供用户参考 Activated button count
 *
 * 主要功能：
 * - 调用 flex_button_read() 函数，读取所有按钮的当前状态
 * - 调用 flex_button_process() 函数，处理按钮事件逻辑
 * - 返回活动按钮的数量
*/
uint8_t flex_button_scan(void)
{
    flex_button_read();
    return flex_button_process();
}
