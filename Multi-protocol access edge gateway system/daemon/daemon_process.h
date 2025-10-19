#if !defined(__DAEMON_PROCESS_H__)
#define __DAEMON_PROCESS_H__

#include <sys/types.h>

#define PROGRAM_NAME "/usr/bin/gateway"//这个指明了我们主程序进程的路径

typedef struct SubProcessStruct
{
    pid_t pid;
    char *name; // 进程名
    char **args; //进程参数
} SubProcess;//子进程结构体
/*
这种结构体常用于进程管理程序，比如：
监控多个子进程
进程池管理
服务管理器
char **args这样定义可以指向字符串数组

// 你启动的程序这样接收参数：
int main(int argc, char *argv[])
{
    // argc = 参数个数
    // argv = 参数数组，就是 char** 类型
    // argv[0] = "program"
    // argv[1] = "arg1"
    // argv[2] = NULL (实际上argv[argc]是NULL)
}
*/
// 初始化守护进程
int daemon_process_init(SubProcess *subprocess, const char *name);
//启动子进程
int daemon_process_start(SubProcess *subprocess);

int daemon_process_stop(SubProcess *subprocess);

#endif // __DAEMON_PROCESS_H__

/*
守护进程的实现方法：有两个文件去实现一个是进程的初始化一个调用接口实现守护进程的逻辑
第一步创建一个子进程的结构体
对子进程进行初始化、利用fork和execve启动子进程、停止子进程

*/
