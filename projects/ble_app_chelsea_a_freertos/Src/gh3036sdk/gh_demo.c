
#include "gh_demo.h"
#include "gh_reg_lists.h"

#include "app_thread.h"

static gh_function_en_union_t s_func_en; 
static uint8_t current_cfg_index = 255;
static uint8_t s_init_flag = 0;

void gh_app_demo_init(void)
{
    int ret = GH_API_OK;
    if(GH_API_OK == gh_demo_init())
    {
        GH_LOG_LVL_DEBUG("gh demo init ok!\r\n");
    }
    else
    {
        GH_LOG_LVL_ERROR("gh demo init fail!\r\n");
        ret = GH_API_INIT_FAIL_ALREADY_INIT;
    }
    ret = GH_RET_HAL_ERR_GET(gh_hal_service_init());
    if(GH_SERVICE_OK == ret)
    {
      GH_LOG_LVL_DEBUG("gh hal service init ok!\r\n");  
    }
    else
    {
        
        GH_LOG_LVL_ERROR("gh hal service init fail = %d!\r\n", ret);
    }
#if (1 == GH_PROTOCOL_EN)
    gh_protocol_init();
#endif
    GH_LOG_LVL_DEBUG("SDK version: %s\r\n", gh_sdk_version_get());
    
    if (GH_API_OK == ret)
    {
        s_init_flag = 1;
        gh_hal_delay_ms(10);
        gh_app_demo_cfg_switch(0);
        gh_hal_delay_ms(10); 
        GH_LOG_LVL_DEBUG("gh demo config download ok!\r\n");
        s_func_en.bits = 0;
        gh_demo_function_get(&s_func_en);
        GH_LOG_LVL_DEBUG("s_func_en.bits = %X!\r\n", s_func_en.bits);
        s_func_en.bits = 0;
    }
    else 
    {
        s_init_flag = 0;
    }
}

void gh_app_demo_deinit(void)
{
    if(GH_API_OK == gh_demo_deinit())
    {
        s_init_flag = 0;
        GH_LOG_LVL_DEBUG("gh demo deinit ok!\r\n");
    }
    else
    {
        GH_LOG_LVL_ERROR("gh demo deinit fail!\r\n");
    }
}

void gh_app_demo_start(uint32_t mode)
{
    if (0 == s_init_flag) {
        GH_LOG_LVL_ERROR("[%s]gh sdk no init!\r\n", __FUNCTION__);
        return;
    }
    s_func_en.bits |= mode;
    gh_assist_en_union_t assist;
    assist.bits = 0;
    assist.assist.assist_gsensor_en = 1;
    gh_demo_assist_config(&s_func_en, &assist);
    gh_demo_function_ctrl(&s_func_en);
}

void gh_app_demo_stop(uint32_t mode)
{
    if (0 == s_init_flag) {
        GH_LOG_LVL_ERROR("[%s]gh sdk no init!\r\n", __FUNCTION__);
        return;
    }
    s_func_en.bits &= ~mode;
    gh_demo_function_ctrl(&s_func_en);
}

void gh_app_demo_cfg_switch(uint8_t index)
{
    if (0 == s_init_flag) {
        GH_LOG_LVL_ERROR("[%s]gh sdk no init!\r\n", __FUNCTION__);
        return;
    }
	if ((index != current_cfg_index) && (index < g_reg_lists_max_size)) {
        current_cfg_index = index;
        gh_demo_config_write ((gh_config_reg_t *) g_reg_lists[index].reg_cfg, g_reg_lists[index].reg_cfg_len);
    }
}

void gh_app_demo_int_process(void)
{
    if (0 == s_init_flag) {
        GH_LOG_LVL_ERROR("[%s]gh sdk no init!\r\n", __FUNCTION__);
        return;
    }
    gh_hal_isr();
}

void health_register_api(void) {
    health_register_api_ctx(
        gh_app_demo_init,
        gh_app_demo_start,
        gh_app_demo_stop,
        gh_app_demo_int_process,
        gh_app_demo_cfg_switch
        );
}

