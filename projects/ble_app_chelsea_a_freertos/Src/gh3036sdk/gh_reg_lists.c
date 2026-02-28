/**
 ****************************************************************************************
 *
 * @file    gh_reg_lists.c
 * @author  GOODIX GH Driver Team
 * @brief   Source file containing project reg lists.
 *
 ****************************************************************************************
 */
#include <stdint.h>
#include "gh_public_api.h"
#include "gh_reg_lists.h"

/**
 * @brief default registers map
 */
const gh_config_reg_t g_reg_list0[] =
{
    {0xffff,0x0001},// virtual reg,
};

const gh_config_reg_t g_reg_list1[] =
{
    {0xffff,0x0002},// virtual reg,
};

const gh_config_reg_t g_reg_list2[] =
{
    {0xffff,0x0003},// virtual reg,
};

const gh_config_reg_t g_reg_list3[] =
{
    {0xffff,0x0004},// virtual reg,
};

/**
 * @brief default registers list
 */
const gh_config_list_t g_reg_lists[] ={
    {g_reg_list0, sizeof(g_reg_list0) / sizeof(g_reg_list0[0])},
    {g_reg_list1, sizeof(g_reg_list1) / sizeof(g_reg_list1[0])},
    {g_reg_list2, sizeof(g_reg_list2) / sizeof(g_reg_list2[0])},
    {g_reg_list3, sizeof(g_reg_list3) / sizeof(g_reg_list3[0])},
};

/**
 * @brief default registers list size
 */
const uint16_t g_reg_lists_max_size = sizeof(g_reg_lists) / sizeof(g_reg_lists[0]);
