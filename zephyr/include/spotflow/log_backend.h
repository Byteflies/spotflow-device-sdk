#ifndef SPOTFLOW_LOG_BACKEND_PUBLIC_H
#define SPOTFLOW_LOG_BACKEND_PUBLIC_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Get the number of log messages that the logging backend dropped since boot.
 *
 * The backend drops the oldest message when its queue of
 * CONFIG_SPOTFLOW_LOG_BACKEND_QUEUE_SIZE messages is full. It drops a new message that it
 * cannot encode or allocate. The count also includes the messages that the Zephyr logging core
 * dropped before they reached the backend. The drops do not leave any trace in the logs.
 *
 * @return The number of log messages dropped since boot.
 */
uint32_t spotflow_log_backend_get_dropped_count(void);

#ifdef __cplusplus
}
#endif

#endif /* SPOTFLOW_LOG_BACKEND_PUBLIC_H */
