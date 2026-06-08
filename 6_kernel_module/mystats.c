#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/uaccess.h>      // 注意：这里是 uaccess，不是 uaccess
#include <linux/jiffies.h>
#include <linux/mm.h>
#include <linux/sched.h>
#include <linux/sched/loadavg.h>  // 提供 avenrun 和 FIXED_1
#include <linux/fs.h>
#include <linux/sysinfo.h>       // si_meminfo 需要

#define PROC_NAME "mystats"

static char message[256] = "No message yet";
static int read_count = 0;
static struct proc_dir_entry *proc_entry;

static int my_show(struct seq_file *m, void *v) {
    unsigned long uptime_sec = jiffies / HZ;
    struct sysinfo si;
    unsigned long avrun[3];

    // 系统运行时间
    seq_printf(m, "System uptime: %lu seconds\n", uptime_sec);

    // 系统平均负载（直接读取 avenrun 数组）
    avrun[0] = avenrun[0];
    avrun[1] = avenrun[1];
    avrun[2] = avenrun[2];
    seq_printf(m, "Load average: %lu.%02lu %lu.%02lu %lu.%02lu\n",
               avrun[0] / FIXED_1, (avrun[0] % FIXED_1) * 100 / FIXED_1,
               avrun[1] / FIXED_1, (avrun[1] % FIXED_1) * 100 / FIXED_1,
               avrun[2] / FIXED_1, (avrun[2] % FIXED_1) * 100 / FIXED_1);

    // 内存信息
    si_meminfo(&si);
    seq_printf(m, "Memory total: %lu KB\n", si.totalram << (PAGE_SHIFT - 10));
    seq_printf(m, "Memory free: %lu KB\n", si.freeram << (PAGE_SHIFT - 10));

    // 进程数量
    unsigned int nr_processes = 0;
    struct task_struct *task;
    for_each_process(task) {
        nr_processes++;
    }
    seq_printf(m, "Number of processes: %u\n", nr_processes);

    // 模块统计
    seq_printf(m, "Read count: %d\n", read_count);
    seq_printf(m, "Last message: %s\n", message);

    return 0;
}

static int my_open(struct inode *inode, struct file *file) {
    read_count++;
    return single_open(file, my_show, NULL);
}

static ssize_t my_write(struct file *file, const char __user *buffer,
                        size_t count, loff_t *pos) {
    char buf[256];
    if (count > 255) count = 255;
    if (copy_from_user(buf, buffer, count))
        return -EFAULT;
    buf[count] = '\0';
    if (buf[count-1] == '\n') buf[count-1] = '\0';
    if (strcmp(buf, "reset") == 0) {
        read_count = 0;
        snprintf(message, sizeof(message), "Read count reset");
    } else {
        snprintf(message, sizeof(message), "%s", buf);
    }
    return count;
}

static const struct proc_ops my_proc_ops = {
    .proc_open = my_open,
    .proc_read = seq_read,
    .proc_write = my_write,
    .proc_lseek = seq_lseek,
    .proc_release = single_release,
};

static int __init my_init(void) {
    proc_entry = proc_create(PROC_NAME, 0666, NULL, &my_proc_ops);
    if (!proc_entry) {
        printk(KERN_ERR "Failed to create /proc/%s\n", PROC_NAME);
        return -ENOMEM;
    }
    printk(KERN_INFO "/proc/%s created\n", PROC_NAME);
    return 0;
}

static void __exit my_exit(void) {
    proc_remove(proc_entry);
    printk(KERN_INFO "/proc/%s removed\n", PROC_NAME);
}

module_init(my_init);
module_exit(my_exit);

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Your Name");
MODULE_DESCRIPTION("/proc stats module (load, memory, processes, msg)");
