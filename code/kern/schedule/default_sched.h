#ifndef __KERN_SCHEDULE_SCHED_RR_H__
#define __KERN_SCHEDULE_SCHED_RR_H__

#include <sched.h>

extern struct sched_class default_sched_class;
extern struct sched_class stride_sched_class;

// ==================== 吴佳璐新增：Challenge1 扩展调度类声明 ====================
extern struct sched_class fifo_sched_class;
extern struct sched_class sjf_sched_class;
extern struct sched_class prio_sched_class;
// ==================== 吴佳璐新增结束 ====================

#endif /* !__KERN_SCHEDULE_SCHED_RR_H__ */

