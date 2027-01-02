"""Print the task's 68k cycle counter, excluding host-side OS traps."""
import sys
from amitools.tools.vamos import main
from amitools.vamos.schedule.scheduler import Scheduler

terminate = Scheduler.terminate_task


def report(self, task):
    print(f'task-cycles={task.get_cycles_run()}', file=sys.stderr)
    return terminate(self, task)


Scheduler.terminate_task = report
sys.exit(main())
