#ifndef SPOTFLOW_PERSISTENT_BUFFER_PUBLIC_H
#define SPOTFLOW_PERSISTENT_BUFFER_PUBLIC_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** Usage statistics of the persistent buffer. */
struct spotflow_persistent_buffer_stats {
	/** Bytes of the flash partition occupied by the ring, including sent data in sectors
	 *  that are not erased yet. */
	size_t bytes_used;
	/** Bytes of the flash partition available before the oldest data is dropped. */
	size_t bytes_free;
	/** Logs and metrics stored in flash and not sent yet. */
	uint32_t messages_stored;
	/** Logs and metrics dropped by the persistent buffer since boot. */
	uint32_t messages_dropped;
};

/** Kinds of the messages that spotflow_persistent_buffer_read() returns. */
#define SPOTFLOW_PERSISTENT_BUFFER_KIND_LOG 1
#define SPOTFLOW_PERSISTENT_BUFFER_KIND_METRIC 2

/** Position of a reader of the stored messages. Zero-initialize it to start at the oldest
 *  message. Its fields are private to the SDK. */
struct spotflow_persistent_buffer_cursor {
	void* sector;
	uint32_t elem_off;
	uint32_t data_off;
	uint16_t data_len;
	uint16_t msg_off;
	uint16_t sector_id;
	bool in_entry;
	uint64_t run_id;
};

/** A message read by spotflow_persistent_buffer_read(). */
struct spotflow_persistent_buffer_message {
	/** SPOTFLOW_PERSISTENT_BUFFER_KIND_LOG or SPOTFLOW_PERSISTENT_BUFFER_KIND_METRIC. */
	uint8_t kind;
	/** Whether the message has been passed to the transport. */
	bool sent;
	/** Run ID of the boot that produced the message, or 0 if it is not known. */
	uint64_t run_id;
	/** Length of the CBOR payload. When it is larger than the buffer, only the start of the
	 *  payload is copied. */
	size_t len;
};

/**
 * @brief Write all queued RAM messages to flash.
 *
 * Returns after the messages are written. Call it from low-battery or shutdown hooks so that
 * the last messages survive a power loss. Requires CONFIG_SPOTFLOW_PERSISTENT_BUFFER.
 *
 * @retval 0 Success.
 * @retval -EAGAIN The buffer is not initialized yet.
 * @retval -ENODEV The buffer failed to initialize, for example due to a missing partition.
 * @retval <0 Other negative errno on a flash error.
 */
int spotflow_persistent_buffer_flush(void);

/**
 * @brief Get usage statistics of the persistent buffer.
 *
 * Reads the flash to count stored messages, so avoid calling it frequently.
 *
 * @param stats Output statistics.
 *
 * @retval 0 Success.
 * @retval -EINVAL @p stats is NULL.
 * @retval -EAGAIN The buffer is not initialized yet.
 * @retval -ENODEV The buffer failed to initialize.
 */
int spotflow_persistent_buffer_get_stats(struct spotflow_persistent_buffer_stats* stats);

/**
 * @brief Erase all data stored in the persistent buffer.
 *
 * Messages that are still queued in RAM are kept.
 *
 * @retval 0 Success.
 * @retval -EAGAIN The buffer is not initialized yet.
 * @retval -ENODEV The buffer failed to initialize.
 * @retval <0 Other negative errno on a flash error.
 */
int spotflow_persistent_buffer_clear(void);

/**
 * @brief Read the next stored log or metric, oldest first.
 * The payload is the CBOR message that is sent to Spotflow. Reading changes neither what is sent
 * nor what is kept. The buffer is locked only while one message is read, so a slow reader does
 * not stop new messages from being stored or sent. Requires CONFIG_SPOTFLOW_PERSISTENT_BUFFER.
 * @param cursor Position of the reader. Zero-initialize it to start at the oldest message.
 * @param buf Buffer for the payload.
 * @param buf_size Size of @p buf.
 * @param msg Output: the kind, state and length of the message.
 * @retval 0 A message was read.
 * @retval -ENOENT No more messages. A later call returns the messages stored since.
 * @retval -ESPIPE The buffer has dropped the data at the cursor, or was cleared. The cursor
 *         now points at the oldest message, so call again to continue.
 * @retval -EINVAL @p cursor, @p buf or @p msg is NULL.
 * @retval -EAGAIN The buffer is not initialized yet.
 * @retval -ENODEV The buffer failed to initialize.
 * @retval <0 Other negative errno on a flash error.
 */
int spotflow_persistent_buffer_read(struct spotflow_persistent_buffer_cursor* cursor, uint8_t* buf,
				    size_t buf_size,
				    struct spotflow_persistent_buffer_message* msg);

#ifdef __cplusplus
}
#endif

#endif /* SPOTFLOW_PERSISTENT_BUFFER_PUBLIC_H */
