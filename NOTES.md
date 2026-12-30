# NOTES

Your lab notebook. Answer in your own words, one or two lines each, and cite the file or command that proved it.

## M0: the real cluster (from recon/ output + the KT docs)
1. Which NUMA node is each GPU on (PCI 01:00.0 and 61:00.0)? Which CPU numbers are local to each?
2. Slurm's GPU 0 is PCI 61:00.0, but nvidia-smi calls it index 1. Why do they disagree? (hint: `CUDA_DEVICE_ORDER`, `gres.conf`)
3. Pick one running job. Find its cgroup. What are its `cpuset.cpus.effective` and `memory.max`? Does `memory.max` match what the job asked for?
4. Read `prolog.sh`. Exactly which command grants GPU access? What does Slurm do to the node if the prolog exits non-zero?
5. Take one line of `sprio -l` and recompute its priority by hand.
6. In `sshare -l`, check that every user's FairShare is k/29. Which rank are you?
7. Trace one `sbatch` from your terminal to a MariaDB row: which daemons, which ports, which scripts, in order.
8. `OverSubscribe=FORCE:4` but `CR_Core_Memory`: what can be shared between jobs, and what never can?
9. What happens to running jobs if slurmctld restarts? What if slurmd restarts?
10. `/dev/nvidia*` is still 0666 (KT §17.2). As a plain SSH user, what could you do that you shouldn't be able to? (Answer this, but don't try it.)

## M1: priority engine (src/sched/, already built; your job is to verify it)
1. Load the real `sshare -l -P` (from recon/anon) into `AssocTree`. Does every FairShare match? If not, where does my Fair Tree model differ from `fair_tree.c` in slurm-22-05-11-1?
2. Why does job 1901 show PRIORITY 4103 when its columns add up to 4102? Explain it using CS:APP 2.4 (floating point → integer conversion).
3. Does `sprio` truncate or round each column? Find a pending job with 8 CPUs (517.86) or read `src/sprio/print.c`. Fix `Priority::*_col()` if I got it wrong.
4. With Fair Tree, can a student ever outrank a researcher? What would have to change in `sshare`?
5. Before 2026-10-15, why did GPU hogs look like light users? Use `compute_billing` with `BillingWeights{}` to show it.

## M2: msrun
- Why `volatile sig_atomic_t`? Why isn't `std::atomic<int>` the textbook answer here?
- The SIGCHLD race and how blocking + sigsuspend fixes it:
- Why do both parent and child call setpgid?
- What survives execve: handlers, ignored signals, the mask?
- Why `_exit` in the child? What would `exit()` run in a C++ program that `_exit` skips?
- Why O_CLOEXEC on the output fd?
- What does `kill(-pid, sig)` do?
- Units of `ru_maxrss` on Linux:


## M2 answers
1. execvp keeps the blocked signal mask, the process group, and open file descriptors (unless O_CLOEXEC). Caught handlers reset to default; ignored signals stay ignored.
2. exit() flushes stdio buffers and runs cleanup. After fork, the child has a copy of the parent's unflushed output, so exit() would print it twice. _exit() ends the process immediately without that.
3. O_CLOEXEC closes the fd automatically at execvp, so the job never sees it. Without it, the job would inherit the output file.
4. kill(-pid, sig) sends the signal to every process in the group whose ID is pid. setpgid(pid, pid) makes the group ID equal the child's PID.
5. ru_maxrss is a field in struct rusage, filled in by wait4. On Linux it is in kilobytes and is the peak RAM (resident memory) the process used.

## M3 step 1: daemon answers PING over a Unix socket
- mslurmctld is a long-running server; mscli is a short-lived client
- socket -> bind -> listen -> accept -> read -> write -> close
- the socket is a file path (/tmp/minislurm.sock), so it only works on this machine
- client gets "connect: No such file or directory" when the daemon is not running

## M3 step 2: the controller keeps a job list in memory
- the daemon owns the list; each mscli call is a short connection
- SUBMIT <command> adds a PENDING job and returns its id
- LIST prints every job; restarting the daemon empties the list (no disk yet)
- single-threaded loop means no locks: one request is handled at a time

#Date    #Learning
20/11/26 I got to know first time what a fork is, nothing but a function that creates new process.
         Then I learned about fork() a syscall, thorugh which I can create a child process,
         which is the exact copy of parent process, like everything from parent it's memory,
         and execution state.
         I solved and understood a puzzle, where I got to know that since printf first stores
         it output in the buffer, it prints to the screen once '/n' hits, and in the file
         when buffer gets full/ program returns. So how while copying in the file using > out.txt
         prints "before twice" instead of once, due to buffer and fork concept.
1/12/26  exec() replaces the child's program with ls -l; the child never returns from execvp even if it succeeds.
         waitpid() makes the parent sleep until the child finishes and collects its exit status, so the parent doesn't continue too early.
         Both processes run everything after fork() unless I split them with if (pid == 0), so the child must call execvp and the parent  must wait.
02/12/26 waitpid() gives the child's status; WIFEXITED says it ended normally and WEXITSTATUS gives its exit code 
         (ls /nonexistent returns 2). Week 1 done. NEXT: M2 msrun, starting with a simple version that runs one command.
03/12/26 We printed the entire child's execution output in one line, i.e it's exit status, the process successfully
         completed or not i.e status, using WEXITSTATUS(status), and finally the elapsed time using now(), which will calculate
         the total time it took for child to finish it's process.
04/12/26 msrun reports the killing signal with WTERMSIG. A job killed by pkill shows exit=0:15 (SIGTERM). Next the time limit(--time)
         which needs alarm() and a signal handler.
05/12/26 msrun --output: open the file with O_CLOEXEC, then dup2 it onto stdout and stderr in the child before execvp. Same idea as bash's > out.
         txt. NEXT: the time limit (--time), with alarm() and signal handlers.
07/12/26 msrun --time step 1: SIGALRM handler sets got_alrm, and alarm(time_limit) is armed in the parent only. Lesson: code after fork runs in  
         both processes, and alarms survive execvp, so the child would have been killed by SIGALRM. NEXT: step 2, make the wait loop react to got_alrm with sigsuspend.
09/12/26 msrun --time step 2: parent blocks SIGALRM and SIGCHLD, then loops with waitpid(WNOHANG) and sigsuspend.
         On alarm it marks TIMEOUT and sends SIGTERM. Blocking closes the race between checking a flag and sleeping. A SIGCHLD handler is needed, or sigsuspend would sleep until the alarm. NEXT: step 3, SIGKILL after --kill-wait if the job ignores SIGTERM.
11/12/26 msrun --time step 3: after SIGTERM, arm alarm (kill_wait). A second alarm sends SIGKILL. alarm(0) after the loop cancels the timer. 
         Found: a job's children survive when only the parent is killed. Fix with process groups (setpgid, kill(-pid)). NEXT: process groups.
13/12/26 msrun process groups: child calls setpgid(0,0) before exec, parent calls setpgid(pid,pid), and every kill
         uses -pid so the whole job tree gets the signal. Found: setpgid from both sides avoids a race where the parent signals before the child has set its group. NEXT: check the m2-test results, then the output and MaxRSS fields.
14/12/26 msrun MaxRSS: switched waitpid to wait4, which also fills in rusage. ru_maxrss is the job's peak resident memory, in KB on Linux.
         Checked with python3 allocating 200 MB. NEXT: work through the m2-test failures one by one.
16/12/26 - msrun: SIGTERM/SIGINT to msrun = CANCELLED (test 11)
- msrun had no handler for SIGTERM, so the default action killed it before it printed the final line
- fix: catch SIGINT/SIGTERM with on_cancel (sets got_cancel), block them with the other signals
- in the wait loop, a cancel works like a timeout: state CANCELLED, SIGTERM the group, SIGKILL after kill-wait
- expected m2-test: passed 12, failed 0, expected-fail 1
- lesson: a background child that keeps the pipe open can make a pipeline wait forever
18/12/26 - msrun: cancel check was inside the alarm branch
- got_cancel was only read when got_alrm was also set, so SIGTERM to msrun was ignored and the job ran to the end (elapsed=30.00s, COMPLETED)
- fix: check got_cancel at loop level, next to got_alrm
- lesson: each flag needs its own check in the loop, not nested inside another one

