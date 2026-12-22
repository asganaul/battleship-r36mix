#pragma once

#include <stddef.h>
#include <stdio.h>

/**
 * port_log_writer.h: background writer of ssb64.log.
 *
 * A disk write can stall for hundreds of milliseconds (a busy or sleeping drive, an antivirus scan). The game thread
 * only appends to a memory buffer. One thread writes the buffer to the file about once a second.
 */

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Starts the writer thread.
 * @param file Open log file. The caller keeps ownership and must stop the writer before closing it.
 * @return 1 when the thread runs, 0 when the caller must write to the file itself.
 */
int port_log_writer_start(FILE *file);

/**
 * Queues text for the file without touching the disk.
 * @param text Bytes to write.
 * @param size Number of bytes.
 * @return 1 when queued, 0 when no writer runs.
 */
int port_log_writer_append(const char *text, size_t size);

/** Asks the thread to write the queued text now. Returns at once. */
void port_log_writer_request_flush(void);

/**
 * Writes everything that is queued and ends the thread. Safe to call from a crash handler: the wait is bounded.
 * @return 1 when the file is no longer in use, 0 when a stalled write still holds it.
 */
int port_log_writer_stop(void);

#ifdef __cplusplus
}
#endif
