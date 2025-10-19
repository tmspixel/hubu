#include "daemon_process.h"
#include <stdlib.h>
#include "thirdparty/log.c/log.h"
#include <unistd.h>
#include <sys/wait.h>
#include <signal.h>
#include <string.h>
/*
函数	                    执行者	                      作用	           是否创建进程
daemon_process_init()	    父进程	                   准备子进程的配置信息	      否
daemon_process_start()	父进程调用，然后创建子进程	     实际创建并启动子进程	    是
*/
int daemon_process_init(SubProcess *subprocess, const char *name)
{
    subprocess->args = malloc(sizeof(char *) * 3);
    if (subprocess->args == NULL)
    {
        log_error("Failed to allocate memory for subprocess args");
        return -1;

    }
    subprocess->name = malloc(sizeof(char) * (strlen(name) + 1));
    if (subprocess->name == NULL)
    {
        log_error("Failed to allocate memory for subprocess name");
        free(subprocess->args);
        return -1;
    }

    strcpy(subprocess->name, name);
    //初始化进程ID表示进程未运行
    subprocess->pid = -1;
    subprocess->args[0] = PROGRAM_NAME;
    subprocess->args[1] = subprocess->name;
    subprocess->args[2] = NULL;
    return 0;
}
/*
subprocess->pid > 0 - 父进程
subprocess->pid == 0 - 子进程
subprocess->pid < 0

时间点	进程数量	执行角色
fork()之前	1个	只有原始父进程
fork()之后	2个	父进程 + 子进程
fork()失败	1个	只有原始父进程

    // fork() 返回值：
    // - 在父进程中：返回子进程的实际PID（如：1234）
    // - 在子进程中：返回 0
    // - 出错时：返回 -1
    fork()＋execve()启动子进程
*/
int daemon_process_start(SubProcess *subprocess)
{
    log_info("Starting subprocess %s", subprocess->name);
    subprocess->pid = fork();
    if (subprocess->pid < 0)
    {
        log_error("Failed to fork subprocess %s", subprocess->name);
        return -1;
    }
    if (subprocess->pid == 0)
    {
        if (execve(PROGRAM_NAME, subprocess->args, __environ) < 0)//execve() 是用于启动一个新程序的系统调用
        //立即停止执行当前程序，并将当前进程替换为由 PROGRAM_NAME 指定的那个程序。将 subprocess->args 作为命
        //令行参数传递给它，并将当前进程的所有环境变量（__environ）原封不动地传递给它。
        {
            log_error("Failed to execve subprocess %s", subprocess->name);
            exit(EXIT_FAILURE);
        }
    }

    return 0;
}


int daemon_process_stop(SubProcess *subprocess)
{
    log_info("Stopping subprocess %s", subprocess->name);
    if (kill(subprocess->pid, SIGTERM) < 0)
    {
        log_error("Failed to kill subprocess %s", subprocess->name);
        return -1;
    }
    if (waitpid(subprocess->pid, NULL, 0) < 0)
    {
        log_error("Failed to wait for subprocess %s", subprocess->name);
        return -1;
    } 
    return 0;
}
/*
kill(subprocess->pid, SIGTERM);        
//        ↑              ↑
//     目标进程ID      信号类型 
SIGTERM  // 优雅终止信号（建议退出）
SIGKILL  // 强制杀死信号（立即终止，无法捕获）
SIGINT   // 中断信号（Ctrl+C）
SIGHUP   // 挂起信号（终端断开）


// 第一个参数：要等待的进程ID
waitpid(1234, ...);  // 等待PID为1234的进程
// 第二个参数：存储进程退出状态（NULL表示不关心）
int status;
waitpid(pid, &status, 0);  // 可以获取退出状态
// 第三个参数：选项
waitpid(pid, NULL, WNOHANG);  // 非阻塞方式，立即返回
waitpid(pid, NULL, 0);        // 阻塞方式，一直等到进程结束

*/