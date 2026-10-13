#include "scheduler_internal.h"
#include "atomic.h"

void free_proc_resources(sched_proc_t* proc) {
   uint8_t can_free_user = 1u;

   if (!proc) {
       return;
   }

   if (proc->argv_block) {
       kfree(proc->argv_block);
       proc->argv_block = NULL;
       proc->argv = NULL;
       proc->argc = 0;
   }

   if (proc->user_mode && proc->page_table_cr3 != 0u && proc->page_table_cr3 != paging_kernel_cr3()) {
       if (count_procs_with_cr3(proc->page_table_cr3) > 1u) {
           can_free_user = 0u;
       }
   }

   if (can_free_user) {
       free_user_space(proc);
   } else {
       clear_user_meta(proc);
   }
}

void release_proc_slot(sched_proc_t* proc) {
   uint64_t proc_cr3;
   uint8_t destroy_space = 0u;

   if (!proc || !proc->used) {
       return;
   }

   proc_cr3 = proc->page_table_cr3;
   close_all_proc_pipe_handles(proc);
   close_all_proc_file_handles(proc);
   free_proc_resources(proc);
   if (proc_cr3 != 0u && proc_cr3 != paging_kernel_cr3() && count_procs_with_cr3(proc_cr3) <= 1u) {
       destroy_space = 1u;
   }
   if (destroy_space) {
       paging_space_destroy(proc_cr3);
   }
   if (proc->kernel_stack_raw) {
       kfree(proc->kernel_stack_raw);
       proc->kernel_stack_raw = NULL;
   }

   net_on_process_exit((int32_t)proc->pid);

   proc->used = 0;
   proc->pid = 0;
   proc->ppid = 0;
   proc->uid = 0;
   proc->thread_group = 0;
   proc->thread_arg = 0;
   proc->thread_mode = 0;
   proc->linux_compat = 0;
   proc->name[0] = '\0';
   proc->state = MYAOS_PROC_NONE;
   proc->exited = 0u;
   proc->background = 0;
   proc->priority = MYAOS_PROC_PRIO_NORMAL;
   proc->sched_budget = 0;
   proc->tty_index = 0;
   proc->cpu_affinity = SCHED_CPU_ANY;
   proc->cpu_limit_ticks = 0;
   proc->vm_limit_bytes = 0u;
   proc->cpu_ticks_used = 0;
   proc->saved_rsp = 0;
   proc->wake_tick = 0;
   proc->run_count = 0;
   proc->last_run_tick = 0;
   proc->exit_code = 0;
   proc->wait_pid = -1;
   proc->wait_exit_ptr = NULL;
   proc->wait_notify_active = 0u;
   proc->wait_notify_clear = 0u;
   proc->wait_notify_reserved0 = 0u;
   proc->wait_notify_mask = 0u;
   proc->wait_notify_out_ptr = NULL;
   proc->wait_notify_deadline = 0u;
   proc->wait_vfork = 0u;
   proc->cwd[0] = '\0';
   proc->entry = NULL;
   proc->kernel_stack_top = 0;
   proc->page_table_cr3 = 0;
   proc->user_region_base = 0;
   proc->user_region_end = 0;
   clear_user_meta(proc);
   mem_zero(proc->pipe_handles, sizeof(proc->pipe_handles));
   mem_zero(proc->file_handles, sizeof(proc->file_handles));
   proc->stdout_redirect = 0;
   proc->stdout_append = 0;
   proc->stdout_truncated = 0;
   proc->stdout_path[0] = '\0';
   proc->ipc_full = 0;
   proc->notify_bits = 0;
   proc->ipc_from = 0;
   proc->ipc_len = 0;
   proc->ipc_data[0] = '\0';
   if (g_proc_count > 0) {
       g_proc_count--;
   }
}

int alloc_proc_slot(void) {
   for (uint32_t i = 0; i < SCHED_MAX_PROCS; i++) {
       if (!g_procs[i].used) {
           return (int)i;
       }
   }
   return -1;
}

int init_proc_common(
   uint32_t slot,
   const char* name,
   int argc,
   const char* const* argv,
   const char* cwd,
   uint8_t background,
   uint32_t ppid
) {
   sched_proc_t* proc = &g_procs[slot];
   sched_proc_t* parent = current_proc();

   mem_zero(proc, sizeof(*proc));
   proc->used = 1;
   proc->pid = g_next_pid++;
   proc->ppid = ppid;
   proc->uid = parent ? parent->uid : 0u;
   proc->thread_mode = 0u;
   proc->linux_compat = 0u;
   proc->thread_group = proc->pid;
   proc->thread_arg = 0u;
   str_copy(proc->name, name ? name : "proc", sizeof(proc->name));
   proc->state = MYAOS_PROC_READY;
   proc->background = background;
   proc->priority = background ? MYAOS_PROC_PRIO_LOW : MYAOS_PROC_PRIO_NORMAL;
   proc->sched_budget = priority_budget(proc->priority);
   proc->tty_index = parent ? parent->tty_index : 0u;
   proc->cpu_affinity = SCHED_CPU_ANY;
   proc->cpu_limit_ticks = 0;
   proc->vm_limit_bytes = 0u;
   proc->cpu_ticks_used = 0;
   proc->exit_code = 0;
   proc->wait_pid = -1;
   proc->wait_exit_ptr = NULL;
   proc->wait_notify_active = 0u;
   proc->wait_notify_clear = 0u;
   proc->wait_notify_reserved0 = 0u;
   proc->wait_notify_mask = 0u;
   proc->wait_notify_out_ptr = NULL;
   proc->wait_notify_deadline = 0u;
   proc->wait_vfork = 0u;
   proc->page_table_cr3 = paging_kernel_cr3();
   proc->user_region_base = 0u;
   proc->user_region_end = 0u;
   str_copy(proc->cwd, cwd && cwd[0] ? cwd : "/", sizeof(proc->cwd));
   proc->stdout_redirect = 0;
   proc->stdout_append = 0;
   proc->stdout_truncated = 0;
   proc->stdout_path[0] = '\0';
   proc->ipc_full = 0;
   proc->notify_bits = 0;
   proc->ipc_from = 0;
   proc->ipc_len = 0;

   if (parent) {
       for (uint32_t i = 0; i < SCHED_MAX_PIPE_HANDLES; i++) {
           uint32_t pipe_slot;
           uint8_t mode;

           if (!parent->pipe_handles[i].used) {
               continue;
           }
           pipe_slot = parent->pipe_handles[i].pipe_slot;
           mode = parent->pipe_handles[i].mode;
           if (!pipe_slot_valid(pipe_slot)) {
               continue;
           }

           proc->pipe_handles[i] = parent->pipe_handles[i];
           if ((mode & PIPE_MODE_READ) != 0u) {
               g_pipes[pipe_slot].readers++;
           }
           if ((mode & PIPE_MODE_WRITE) != 0u) {
               g_pipes[pipe_slot].writers++;
           }
       }

       for (uint32_t i = 0; i < SCHED_MAX_FILE_HANDLES; i++) {
           if (!parent->file_handles[i].used) {
               continue;
           }
           if (clone_proc_file_handle(&proc->file_handles[i], &parent->file_handles[i]) != 0) {
               close_all_proc_pipe_handles(proc);
               close_all_proc_file_handles(proc);
               proc->used = 0;
               return -1;
           }
       }
   }

   proc->kernel_stack_raw = kmalloc(SCHED_STACK_SIZE + 16u);
   if (!proc->kernel_stack_raw) {
       close_all_proc_pipe_handles(proc);
       close_all_proc_file_handles(proc);
       proc->used = 0;
       return -1;
   }

   proc->kernel_stack_top = ((uint64_t)(uintptr_t)proc->kernel_stack_raw + (uint64_t)SCHED_STACK_SIZE) & ~0xFULL;

   if (duplicate_argv(argc, argv, &proc->argv, &proc->argv_block) != 0) {
       kfree(proc->kernel_stack_raw);
       proc->kernel_stack_raw = NULL;
       proc->kernel_stack_top = 0;
       close_all_proc_pipe_handles(proc);
       close_all_proc_file_handles(proc);
       proc->used = 0;
       return -1;
   }
   proc->argc = argc;

   g_proc_count++;
   return 0;
}

void wake_sleepers(uint64_t tick_now) {
   for (uint32_t i = 0; i < SCHED_MAX_PROCS; i++) {
       sched_proc_t* proc = &g_procs[i];

       if (!proc->used) {
           continue;
       }
       if (proc->state == MYAOS_PROC_SLEEPING && proc->wake_tick <= tick_now) {
           proc->state = MYAOS_PROC_READY;
           proc->wake_tick = 0;
           continue;
       }
       if (proc->state == MYAOS_PROC_BLOCKED &&
           proc->wait_notify_active &&
           proc->wait_notify_deadline != 0u &&
           proc->wait_notify_deadline <= tick_now) {
           if (proc->wait_notify_out_ptr) {
               proc_write_u32_ptr(proc, proc->wait_notify_out_ptr, 0u);
           }
           proc->wait_notify_active = 0u;
           proc->wait_notify_clear = 0u;
           proc->wait_notify_reserved0 = 0u;
           proc->wait_notify_mask = 0u;
           proc->wait_notify_out_ptr = NULL;
           proc->wait_notify_deadline = 0u;
           proc->wait_pid = -1;
           proc->wait_vfork = 0u;
           proc->state = MYAOS_PROC_READY;
           continue;
       }
       if (proc->state == MYAOS_PROC_BLOCKED &&
           proc->wait_address_active &&
           proc->wait_address_deadline != 0u &&
           proc->wait_address_deadline <= tick_now) {
           proc->wait_address_active = 0u;
           proc->wait_address_size = 0u;
           proc->wait_address = 0u;
           proc->wait_address_deadline = 0u;
           if (proc->saved_rsp) ((isr_context_t*)(uintptr_t)proc->saved_rsp)->rax = (uint64_t)-1;
           proc->state = MYAOS_PROC_READY;
       }
   }
}

void maybe_wake_notify_waiter(sched_proc_t* proc) {
   uint32_t mask;
   uint32_t bits;

   if (!proc || !proc->used || proc->state != MYAOS_PROC_BLOCKED || !proc->wait_notify_active) {
       return;
   }

   mask = proc->wait_notify_mask ? proc->wait_notify_mask : 0xFFFFFFFFu;
   bits = proc->notify_bits & mask;
   if (bits == 0u) {
       return;
   }

   if (proc->wait_notify_out_ptr) {
       proc_write_u32_ptr(proc, proc->wait_notify_out_ptr, bits);
   }
   if (proc->wait_notify_clear) {
       proc->notify_bits &= ~bits;
   }

   proc->wait_notify_active = 0u;
   proc->wait_notify_clear = 0u;
   proc->wait_notify_reserved0 = 0u;
   proc->wait_notify_mask = 0u;
   proc->wait_notify_out_ptr = NULL;
   proc->wait_notify_deadline = 0u;
   proc->wait_pid = -1;
   proc->wait_vfork = 0u;
   proc->state = MYAOS_PROC_READY;
}

void maybe_wake_waiters(uint32_t child_slot) {
   sched_proc_t* child = &g_procs[child_slot];

   for (uint32_t i = 0; i < SCHED_MAX_PROCS; i++) {
       sched_proc_t* proc = &g_procs[i];
       if (!proc->used || proc->state != MYAOS_PROC_BLOCKED) {
           continue;
       }
       if (proc->wait_notify_active) {
           continue;
       }
       if (proc->wait_address_active) {
           continue;
       }
       if (proc->wait_pid != -1 && proc->wait_pid != (int32_t)child->pid) {
           continue;
       }
       if (proc->wait_exit_ptr) {
           proc_write_i32_ptr(proc, proc->wait_exit_ptr, child->exit_code);
       }
       proc->wait_exit_ptr = NULL;
       proc->wait_pid = -1;
       proc->wait_vfork = 0u;
       proc->state = MYAOS_PROC_READY;
   }
}

void wake_vfork_parent(uint32_t parent_pid, uint32_t child_pid) {
   if (parent_pid == 0u || child_pid == 0u) {
       return;
   }

   for (uint32_t i = 0; i < SCHED_MAX_PROCS; i++) {
       sched_proc_t* parent = &g_procs[i];
       if (!parent->used || parent->pid != parent_pid) {
           continue;
       }
       if (!parent->wait_vfork || parent->wait_pid != (int32_t)child_pid) {
           break;
       }
       parent->wait_vfork = 0u;
       parent->wait_pid = -1;
       parent->wait_exit_ptr = NULL;
       parent->wait_notify_active = 0u;
       parent->wait_notify_clear = 0u;
       parent->wait_notify_reserved0 = 0u;
       parent->wait_notify_mask = 0u;
       parent->wait_notify_out_ptr = NULL;
       parent->wait_notify_deadline = 0u;
       if (parent->state == MYAOS_PROC_BLOCKED) {
           parent->state = MYAOS_PROC_READY;
       }
       break;
   }
}

int find_child_slot(uint32_t parent_pid, int32_t pid, uint8_t require_zombie) {
   for (uint32_t i = 0; i < SCHED_MAX_PROCS; i++) {
       if (!g_procs[i].used || g_procs[i].ppid != parent_pid) {
           continue;
       }
       if (pid != -1 && (int32_t)g_procs[i].pid != pid) {
           continue;
       }
       if (require_zombie && !g_procs[i].exited && g_procs[i].state != MYAOS_PROC_ZOMBIE) {
           continue;
       }
       return (int)i;
   }
   return -1;
}

uint64_t schedule_switch(
   uint64_t current_rsp,
   uint64_t tick_now,
   uint8_t timer_preempt,
   uint8_t allow_timer_preempt,
   uint8_t nested_kernel_irq
) {
   uint32_t cpu_index = scheduler_cpu_index();
   uint32_t current_slot = g_current_slots[cpu_index];
   volatile resched_mode_t* resched_mode = scheduler_current_resched_ptr();
   uint64_t* last_switch_tick = scheduler_current_last_switch_ptr();
   sched_proc_t* current = NULL;
   uint32_t current_group = 0u;
   uint32_t next;

   if (current_slot < SCHED_MAX_PROCS && g_procs[current_slot].used) {
       current = &g_procs[current_slot];
       current_group = current->thread_group ? current->thread_group : current->pid;
   }

   if (timer_preempt && current && current->page_table_cr3 != 0u &&
       paging_current_cr3() != current->page_table_cr3) {
       /* Some kernel paths temporarily switch to another process address
          space (CR3) while constructing that process. Avoid timer-driven
          preemption in that window, otherwise resume may happen with a
          different CR3 than the code expects. */
       wake_sleepers(tick_now);
       return current_rsp;
   }

   if (timer_preempt && !allow_timer_preempt) {
       /* While handling a kernel-mode interrupt, do not time-slice preempt
          arbitrary syscall paths. Still honor explicit cooperative yields
          requested by kernel code (RESCHED_SAVE / RESCHED_DROP). */
       wake_sleepers(tick_now);
       if (nested_kernel_irq) {
           return current_rsp;
       }
       if (!current || (*resched_mode != RESCHED_SAVE && *resched_mode != RESCHED_DROP)) {
           return current_rsp;
       }
   }

   if (timer_preempt && allow_timer_preempt && current && current->used &&
       !current->exited && current->state == MYAOS_PROC_RUNNING && current->user_mode) {
       current->cpu_ticks_used++;
       if (current->cpu_limit_ticks != 0u && current->cpu_ticks_used >= current->cpu_limit_ticks) {
           current->exit_code = -9;
           current->exited = 1u;
           current->state = MYAOS_PROC_ZOMBIE;
           current->wake_tick = 0;
           current->wait_pid = -1;
           current->wait_exit_ptr = NULL;
           current->wait_notify_active = 0u;
           current->wait_notify_clear = 0u;
           current->wait_notify_reserved0 = 0u;
           current->wait_notify_mask = 0u;
           current->wait_notify_out_ptr = NULL;
           current->wait_notify_deadline = 0u;
           current->wait_vfork = 0u;
           wake_vfork_parent(current->ppid, current->pid);
           maybe_wake_waiters(current_slot);
           *resched_mode = RESCHED_DROP;
       }
   }

   wake_sleepers(tick_now);

   if (!g_started || g_proc_count == 0) {
       *resched_mode = RESCHED_NONE;
       return current_rsp;
   }

   sched_proc_t* preferred_parent = NULL;

   if (current && current->exited) {
       sched_proc_t* parent = find_proc_by_pid((int32_t)current->ppid);

       if (parent && parent->used && !parent->exited &&
           parent->state == MYAOS_PROC_READY &&
           proc_can_run_on_cpu(parent, cpu_index)) {
           preferred_parent = parent;
       }
   }

   if (current && timer_preempt && *resched_mode == RESCHED_NONE) {
       if (tick_now - *last_switch_tick < g_slice_ticks) {
           return current_rsp;
       }
       current->saved_rsp = current_rsp;
       if (!current->exited && current->state == MYAOS_PROC_RUNNING) {
           current->state = MYAOS_PROC_READY;
       }
   } else if (current && *resched_mode == RESCHED_SAVE) {
       current->saved_rsp = current_rsp;
       if (!current->exited && current->state == MYAOS_PROC_RUNNING) {
           current->state = MYAOS_PROC_READY;
       }
   }

   next = preferred_parent
              ? (uint32_t)(preferred_parent - g_procs)
              : (current && current_group != 0u)
              ? find_next_ready_with_budget_group(current_slot, cpu_index, current_group)
              : SCHED_INVALID_SLOT;
   if (next == SCHED_INVALID_SLOT) {
       next = (current_slot == SCHED_INVALID_SLOT) ? first_ready_slot(cpu_index) : find_next_ready(current_slot, cpu_index);
   }
   while (next != SCHED_INVALID_SLOT) {
       uint8_t expected_state = MYAOS_PROC_READY;
       if (mya_atomic_compare_exchange_u8(
               &g_procs[next].state,
               &expected_state,
               MYAOS_PROC_RUNNING)) {
           break;
       }
       next = find_next_ready(next, cpu_index);
   }
   if (next == SCHED_INVALID_SLOT) {
       sched_proc_t* idle = find_proc_by_pid(0);

       if (idle && idle->used && !idle->exited &&
           proc_can_run_on_cpu(idle, cpu_index)) {
           if (idle->state != MYAOS_PROC_READY) {
               idle->state = MYAOS_PROC_READY;
           }
           if (idle->sched_budget == 0u) {
               idle->sched_budget = priority_budget(idle->priority);
           }
           next = (uint32_t)(idle - g_procs);
       }
   }
   if (next == SCHED_INVALID_SLOT) {
        if (current && current->used && !current->exited &&
            (current->state == MYAOS_PROC_READY || current->state == MYAOS_PROC_RUNNING) &&
            proc_can_run_on_cpu(current, cpu_index)) {
            current->state = MYAOS_PROC_RUNNING;
            *last_switch_tick = tick_now;
            *resched_mode = RESCHED_NONE;
            gdt_set_kernel_stack(current->kernel_stack_top);
            (void)paging_switch_to(current->page_table_cr3);
            load_proc_fs_base(current);
            return current->saved_rsp ? current->saved_rsp : current_rsp;
        }
        if (current && current->exited) {
            sched_proc_t* idle = find_proc_by_pid(0);

            if (idle && idle->used && !idle->exited && proc_can_run_on_cpu(idle, cpu_index)) {
                uint32_t idle_slot = (uint32_t)(idle - g_procs);

                if (idle->state != MYAOS_PROC_READY) {
                    idle->state = MYAOS_PROC_READY;
                }
                g_current_slots[cpu_index] = idle_slot;
                if (idle->sched_budget > 0u) {
                    idle->sched_budget--;
                }
                idle->run_count++;
                idle->last_run_tick = tick_now;
                *last_switch_tick = tick_now;
                *resched_mode = RESCHED_NONE;
                gdt_set_kernel_stack(idle->kernel_stack_top);
                (void)paging_switch_to(idle->page_table_cr3);
                load_proc_fs_base(idle);
                return idle->saved_rsp ? idle->saved_rsp : current_rsp;
            }
        }
        *resched_mode = RESCHED_NONE;
        return current_rsp;
   }

   (void)allow_timer_preempt;
   g_current_slots[cpu_index] = next;
   if (g_procs[next].sched_budget > 0u) {
       g_procs[next].sched_budget--;
   }
   g_procs[next].run_count++;
   g_procs[next].last_run_tick = tick_now;
   *last_switch_tick = tick_now;
   *resched_mode = RESCHED_NONE;
   gdt_set_kernel_stack(g_procs[next].kernel_stack_top);
   (void)paging_switch_to(g_procs[next].page_table_cr3);
   load_proc_fs_base(&g_procs[next]);
   return g_procs[next].saved_rsp;
}
