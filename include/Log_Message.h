#ifndef __LOG_MESSAGE_H__
#define __LOG_MESSAGE_H__

#include <unistd.h>
#include <sys/syscall.h>

#ifdef __cplusplus
extern "C"{
#endif

#define TRACE	0
#define INFO	1
#define WARN	2
#define ERROR	3
#define FATAL	4

/**日志输出级别**/
#define LOG_LEVEL 1
/**日志内内存最大限制, 3G**/
#define MEM_USE_LIMIT (3u * 1024 * 1024 * 1024)
/**日志单个内存块最大限制, 10M**/
#define BUF_USE_LIMIT (10u * 1024* 1024)
/**单个日志文件最大字节数, 30M**/
#define LOG_USE_LIMIT (30 * 1024 * 1024)
/**一行日志最大字节数, 超过部分丢弃**/
#define LOG_LEN_LIMIT (4 * 1024)//4K
/**日志缓冲区内存最大限制满了，需要等待多长时间可以继续写日志,单位：秒**/
#define RELOG_THRESOLD 5
/**多长时间将内存块内容写入日志, 单位秒**/
#define BUFF_WAIT_TIME 0
/**日志保留天数**/
#define LOG_RETENTION_DAYS 30

void Log_Init(const char* log_dir, const char* prog_name);
void log_try_append(const char *lvl, const char* format, ...);
void hex_try_append(const char* lvl, pid_t pid, const char* head, unsigned char *buffer, int buffer_len);

#define LOG_INIT(log_dir, prog_name)				Log_Init(log_dir, prog_name)
#define log_message(type, fmt, args...) \
	do { \
		switch(type){ \
			case TRACE: \
				if(LOG_LEVEL <= TRACE){ \
					log_try_append("[ TRACE ]", "[%u]" fmt "\n", syscall(__NR_gettid), ##args); \
				} \
				break; \
			case INFO: \
				if(LOG_LEVEL <= INFO){ \
					log_try_append("[ INFO  ]", "[%u]" fmt "\n", syscall(__NR_gettid), ##args); \
				} \
				break; \
			case WARN: \
				if(LOG_LEVEL <= WARN){ \
					log_try_append("[ WARN  ]", "[%u]%s:%d(%s): " fmt "\n", syscall(__NR_gettid), __FILE__, __LINE__, __FUNCTION__, ##args); \
				} \
				break; \
			case ERROR: \
				if(LOG_LEVEL <= ERROR){ \
					log_try_append("[ ERROR ]", "[%u]%s:%d(%s): " fmt "\n", syscall(__NR_gettid), __FILE__, __LINE__, __FUNCTION__, ##args); \
				} \
				break; \
			case FATAL: \
				if(LOG_LEVEL <= FATAL){ \
					log_try_append("[ FATAL ]", "[%u]%s:%d(%s): " fmt "\n", syscall(__NR_gettid), __FILE__, __LINE__, __FUNCTION__, ##args); \
				} \
				break; \
		} \
	} while(0)

#define hex_message(type, head, buffer, buffer_len) \
	do { \
		switch(type){ \
			case TRACE: \
				if(LOG_LEVEL <= TRACE){ \
					hex_try_append("[ TRACE ]", syscall(__NR_gettid), head, buffer, buffer_len); \
				} \
				break; \
			case INFO: \
				if(LOG_LEVEL <= INFO){ \
					hex_try_append("[ INFO  ]", syscall(__NR_gettid), head, buffer, buffer_len); \
				} \
				break; \
			case WARN: \
				if(LOG_LEVEL <= WARN){ \
					hex_try_append("[ WARN  ]", syscall(__NR_gettid), head, buffer, buffer_len); \
				} \
				break; \
			case ERROR: \
				if(LOG_LEVEL <= ERROR){ \
					hex_try_append("[ ERROR ]", syscall(__NR_gettid), head, buffer, buffer_len); \
				} \
				break; \
			case FATAL: \
				if(LOG_LEVEL <= FATAL){ \
					hex_try_append("[ FATAL ]", syscall(__NR_gettid), head, buffer, buffer_len); \
				} \
				break; \
		} \
	} while(0)

#ifdef __cplusplus
}
#endif

#endif
