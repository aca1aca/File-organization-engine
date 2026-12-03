/*
 * log.h - Blocked binary operation log (f = 6).
 */
#ifndef LOG_H
#define LOG_H

void log_append(int device_id, const char *operation);
void log_print_report(void);

#endif /* LOG_H */
