/**
 * @defgroup slermes_gateway Gateway
 * @brief Multi-platform messaging gateway.
 *
 * Routes messages between 19+ platforms and the agent loop.
 * Handles platform adapters, message queues, rate limiting,
 * markdown formatting, and media attachments.
 *
 * @{
 */
#ifndef SLERMES_GATEWAY_H
#define SLERMES_GATEWAY_H

/* ================================================================
 *  Core types (self-contained, no platform APIs)
 * ================================================================ */
#include "slermes_gateway_types.h"

/* ================================================================
 *  Core gateway APIs
 * ================================================================ */
#include "slermes_gateway_core.h"
#include "slermes_gateway_queue.h"
#include "slermes_gateway_rate_limiter.h"
#include "slermes_gateway_pool.h"
#include "slermes_gateway_platform.h"
#include "slermes_gateway_forensics.h"
#include "slermes_gateway_sticker_cache.h"
#include "slermes_gateway_mirror.h"
#include "slermes_gateway_slash_access.h"
#include "slermes_gateway_delivery.h"
#include "slermes_gateway_display_config.h"
#include "slermes_gateway_runtime_footer.h"
#include "slermes_gateway_channel_directory.h"
#include "slermes_gateway_pairing.h"
#include "slermes_gateway_memory_monitor.h"

/* ================================================================
 *  Platform-specific APIs (include only what you need)
 * ================================================================ */

/* Telegram */
#include "slermes_gateway_telegram.h"

/* Discord */
#include "slermes_gateway_discord.h"

/* Webhook / API Server */
#include "slermes_gateway_webhook.h"

/* Slack */
#include "slermes_gateway_slack.h"

/* Matrix */
#include "slermes_gateway_matrix.h"

/* Mattermost */
#include "slermes_gateway_mattermost.h"

/* WhatsApp */
#include "slermes_gateway_whatsapp.h"

/* Email */
#include "slermes_gateway_email.h"

/* Signal */
#include "slermes_gateway_signal.h"

/* HomeAssistant */
#include "slermes_gateway_homeassistant.h"

/* SMS / Twilio */
#include "slermes_gateway_sms.h"

/* Feishu (Lark) */
#include "slermes_gateway_feishu.h"

/* WeCom (WeChat Work) */
#include "slermes_gateway_wecom.h"

/* DingTalk */
#include "slermes_gateway_dingtalk.h"

/* QQ Bot */
#include "slermes_gateway_qqbot.h"

/* BlueBubbles (iMessage) */
#include "slermes_gateway_bluebubbles.h"

/* Microsoft Graph Webhook */
#include "slermes_gateway_msgraph.h"

/* Weixin (iLink Bot API) */
#include "slermes_gateway_weixin.h"

/* Yuanbao */
#include "slermes_gateway_yuanbao.h"

/** @} */
#endif /* SLERMES_GATEWAY_H */
/* Entry point — gateway main */
int slermes_gateway_main(int argc, char **argv);
