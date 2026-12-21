/* ---------- headers */

#include "foundation\threadlib\jobmanager\test\job_manager_test.h"

#include "baselib\synchronized_value_windows.h"
#include "baselib\system_time_windows.h"
#include "baselib\system_time_xenon.h"
#include "baselib\thread_execution_windows.h"
#include "core\corelib\cseries\cseries_asserts.h"
#include "core\corelib\cseries\cseries_memory.h"
#include "foundation\baselib\datatypes\indexed_list.h"
#include "foundation\baselib\datatypes\indexed_pool.h"
#include "foundation\baselib\errors\output\output_globals.h"
#include "foundation\threadlib\jobmanager\job_manager.h"
#include "foundation\threadlib\multithreading\profiler\mt_profiler_context.h"

#undef __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__
#define __FILE_TAG_DEBUG_UNTRACKED_JUL_11_2011__ "C:\\SD\\Reach\\Publishing\\Main\\shared\\engine\\source\\foundation\\threadlib\\jobmanager\\test\\job_manager_test.cpp"

/* ---------- constants */

/* ---------- definitions */

extern "C" unsigned long lbl_85395D10;
extern "C" unsigned long lbl_85395D14;

namespace JMTest
{
    struct s_largescale_timing
    {
        __int64 start_time;
        __int64 end_time;
        long thread_index;
        long padding;
    };

    template<long t_relinquish, long t_timeline>
    void check_dependency_largescale(void)
    {
        c_jm_work_unit_handle & work_unit_handle = job_manager_get_default_work_unit();
        assert_tag_debug_untracked_jul_11_2011(332, work_unit_handle.valid());

        c_job local_jobs[26];
        c_job_handle added_handles[26];
        c_synchronized_int32 thread_done;
        unsigned long wait_durations[4] = { 500, 1000, 1500, 2000 };
        unsigned long thread_order[26];
        s_largescale_timing job_times[26];
        thread_done.set(reinterpret_cast<long>(thread_order));

        for (unsigned long job_index = 0; job_index < 26; job_index++)
        {
            local_jobs[job_index].setup(
                test_signature2,
                job_index,
                wait_durations[job_index & 3],
                reinterpret_cast<unsigned long>(&thread_done),
                reinterpret_cast<unsigned long>(&job_times[job_index]));
            added_handles[job_index] = work_unit_handle.add_job(local_jobs[job_index], 2);
        }

        work_unit_handle.a_depends_on_b(added_handles[3], added_handles[0]);
        work_unit_handle.a_depends_on_b(added_handles[3], added_handles[1]);
        work_unit_handle.a_depends_on_b(added_handles[3], added_handles[2]);
        work_unit_handle.a_depends_on_b(added_handles[4], added_handles[3]);
        work_unit_handle.a_depends_on_b(added_handles[5], added_handles[4]);
        work_unit_handle.a_depends_on_b(added_handles[6], added_handles[4]);
        work_unit_handle.a_depends_on_b(added_handles[7], added_handles[4]);
        work_unit_handle.a_depends_on_b(added_handles[8], added_handles[5]);
        work_unit_handle.a_depends_on_b(added_handles[9], added_handles[6]);
        work_unit_handle.a_depends_on_b(added_handles[10], added_handles[7]);
        work_unit_handle.a_depends_on_b(added_handles[11], added_handles[8]);
        work_unit_handle.a_depends_on_b(added_handles[11], added_handles[9]);
        work_unit_handle.a_depends_on_b(added_handles[11], added_handles[10]);
        work_unit_handle.a_depends_on_b(added_handles[12], added_handles[11]);
        work_unit_handle.a_depends_on_b(added_handles[13], added_handles[11]);
        work_unit_handle.a_depends_on_b(added_handles[14], added_handles[11]);
        work_unit_handle.a_depends_on_b(added_handles[15], added_handles[12]);
        work_unit_handle.a_depends_on_b(added_handles[15], added_handles[13]);
        work_unit_handle.a_depends_on_b(added_handles[15], added_handles[14]);

        work_unit_handle.activate_array(added_handles, 26);
        __int64 base_ticks = system_performance_timer_get();

        if (t_relinquish)
        {
            work_unit_handle.relinquish_until_done(added_handles[15]);
        }
        else
        {
            work_unit_handle.do_not_use_wait_until_all_work_done();
        }

        unsigned long res0 = find_in_list(0, thread_order, 0, 3);
        unsigned long res1 = find_in_list(1, thread_order, 0, 3);
        unsigned long res2 = find_in_list(2, thread_order, 0, 3);
        unsigned long res3 = find_in_list(3, thread_order, 3, 1);
        unsigned long res4 = find_in_list(4, thread_order, 4, 1);
        unsigned long res5 = find_in_list(5, thread_order, 5, 3);
        unsigned long res6 = find_in_list(6, thread_order, 5, 3);
        unsigned long res7 = find_in_list(7, thread_order, 5, 3);
        unsigned long res8 = find_in_list(7, thread_order, res5 + 1, 10 - res5);
        unsigned long res9 = find_in_list(8, thread_order, res6 + 1, 10 - res6);
        unsigned long resa = find_in_list(10, thread_order, res7 + 1, 10 - res7);
        unsigned long resb = find_in_list(11, thread_order, 11, 1);
        unsigned long resc = find_in_list(12, thread_order, 12, 3);
        unsigned long resd = find_in_list(13, thread_order, 12, 3);
        unsigned long rese = find_in_list(14, thread_order, 12, 3);
        unsigned long resf = find_in_list(15, thread_order, 15, 1);

        assert_tag_debug_untracked_jul_11_2011(435, res0 != 0xffffffff);
        assert_tag_debug_untracked_jul_11_2011(436, res1 != 0xffffffff);
        assert_tag_debug_untracked_jul_11_2011(437, res2 != 0xffffffff);
        assert_tag_debug_untracked_jul_11_2011(438, res3 != 0xffffffff);
        assert_tag_debug_untracked_jul_11_2011(440, res4 != 0xffffffff);
        assert_tag_debug_untracked_jul_11_2011(441, res5 != 0xffffffff);
        assert_tag_debug_untracked_jul_11_2011(442, res6 != 0xffffffff);
        assert_tag_debug_untracked_jul_11_2011(443, res7 != 0xffffffff);
        assert_tag_debug_untracked_jul_11_2011(445, res8 != 0xffffffff);
        assert_tag_debug_untracked_jul_11_2011(446, res9 != 0xffffffff);
        assert_tag_debug_untracked_jul_11_2011(447, resa != 0xffffffff);
        assert_tag_debug_untracked_jul_11_2011(448, resb != 0xffffffff);
        assert_tag_debug_untracked_jul_11_2011(450, resc != 0xffffffff);
        assert_tag_debug_untracked_jul_11_2011(451, resd != 0xffffffff);
        assert_tag_debug_untracked_jul_11_2011(452, rese != 0xffffffff);
        assert_tag_debug_untracked_jul_11_2011(453, resf != 0xffffffff);

        long limit_width = 256;
        char space_text[257] = "                                                                                                                                                                                                                                                                ";
        char num_header[257] = "0     1     2     3     4     5     6     7     8     9     0     1     2     3     4     5     6     7     8     9     0     1     2     3     4     5     6     7     8     9     0     1     2     3     4     5     6     7     8     9     0     1     2   ";
        char bar_chars[257] = "----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------";

        if ((t_timeline & 1) != 0)
        {
            output_debug("0x%08x[%c](%4d) %s", 0, ' ', 0, num_header);
        }

        for (unsigned long i = 0; i < 26; i++)
        {
            __int64 t_start = job_times[i].start_time;
            __int64 t_end = job_times[i].end_time;
            double start_time_ms = static_cast<double>(t_start - base_ticks) / static_cast<double>(system_performance_timer_frequency() / 1000);
            double t_ms_end = static_cast<double>(t_end - base_ticks) / static_cast<double>(system_performance_timer_frequency() / 1000);
            long start_col = static_cast<long>(start_time_ms * 6.0);
            long span = static_cast<long>((t_ms_end - start_time_ms) * 6.0);
            if (static_cast<unsigned long>(span) > 256)
            {
                span = 256;
            }
            if (static_cast<unsigned long>(start_col) > 256)
            {
                start_col = 0;
            }

            char bar[512];
            csmemcpy(bar, bar_chars + start_col, span);
            bar[span] = '\0';
            if ((t_timeline & 1) != 0)
            {
                output_debug("0x%08x[%c](%4d) %s%s", job_times[i].thread_index, 'a' + static_cast<char>(i), wait_durations[i & 3], space_text + 256 - start_col, bar);
            }
            job_times[i].start_time = start_col;
            job_times[i].end_time = span;
        }

        unsigned long active_t = job_times[0].thread_index;
        while (active_t != 0xFFFFFFFF)
        {
            char line[256];
            csmemset(line, ' ', 256);
            line[255] = '\0';
            for (unsigned long j = 0; j < 26; j++)
            {
                if (job_times[j].thread_index == active_t)
                {
                    job_times[j].thread_index = 0xFFFFFFFF;
                    __int64 s = job_times[j].start_time;
                    __int64 w = job_times[j].end_time;
                    line[s] = '<';
                    for (unsigned long k = 1; k < w - 1; k++)
                    {
                        line[s + k] = '-';
                    }
                    line[s + w - 1] = '>';
                    line[s + (w >> 1)] = static_cast<char>(static_cast<char>(j) + 'a');
                }
            }
            if ((t_timeline & 2) != 0)
            {
                output_debug("0x%08x[%c](%4d) %s", active_t, ' ', 0, line);
            }
            active_t = 0xFFFFFFFF;
            for (unsigned long k = 0; active_t == 0xFFFFFFFF && k < 26; k++)
            {
                if (job_times[k].thread_index != 0xFFFFFFFF)
                {
                    active_t = job_times[k].thread_index;
                }
            }
        }
    }

    template<long t_block_wait>
    void check_wait_single(void)
    {
        c_jm_work_unit_handle & work_unit_handle = job_manager_get_default_work_unit();
        assert_tag_debug_untracked_jul_11_2011(102, work_unit_handle.valid());

        c_job job;
        c_job_handle job_handle;
        unsigned long job_param = 100;
        job.setup(test_signature, 0, job_param, 0, 0);
        job_handle = work_unit_handle.add_job(job, 2);
        work_unit_handle.activate(job_handle);

        unsigned long begin_time = system_milliseconds();
        if (t_block_wait)
        {
            work_unit_handle.block_wait_until_done(job_handle);
        }
        else
        {
            bool still_waiting = true;
            unsigned long poll_count = 0;
            while (still_waiting)
            {
                still_waiting = !work_unit_handle.job_is_done(job_handle);
                if (still_waiting)
                {
                    output_debug("(%3d): waiting for job to be done manually while doing my own thing", poll_count);
                    poll_count++;
                    thread_sleep(10);
                }
            }
        }

        unsigned long complete_time = system_milliseconds();
        unsigned long t = complete_time - begin_time;
        assert_tag_debug_untracked_jul_11_2011(146, t > 50);
    }
}

/* ---------- prototypes */

/* ---------- globals */

/* ---------- public code */

namespace JMTest
{
    void simple_runonce(void)
    {
        c_jm_work_unit_handle & work_unit_handle = job_manager_get_default_work_unit();
        assert_tag_debug_untracked_jul_11_2011(37, work_unit_handle.valid());

        c_job job(test_signature, 1122, 0, 0, 0);
        job.execute(0, c_job_handle(), job_manager_get_default_work_unit());
    }

    void simple_run_many(void)
    {
        c_jm_work_unit_handle & work_unit_handle = job_manager_get_default_work_unit();
        assert_tag_debug_untracked_jul_11_2011(55, work_unit_handle.valid());

        c_synchronized_int32 done_count;
        c_job jobs[100];
        c_job_handle job_handles[100];
        unsigned __int64 debug_entries[100];
        done_count.set(reinterpret_cast<long>(debug_entries));

        for (unsigned long i = 0; i < 100; i++)
        {
            jobs[i].setup(
                test_signature,
                i,
                (reinterpret_cast<unsigned long>(&jobs[i]) & 0xF) * 5,
                reinterpret_cast<unsigned long>(&done_count),
                0);
            job_handles[i] = work_unit_handle.add_job(jobs[i], 2);
        }

        for (unsigned long i = 0; i < 100; i++)
        {
            work_unit_handle.activate(job_handles[i]);
        }

        work_unit_handle.do_not_use_wait_until_all_work_done();

        unsigned long * cursor = reinterpret_cast<unsigned long *>(debug_entries);
        for (unsigned long i = 0; i < 100; i++)
        {
            output_debug("%3d test entry point (0x%08x)  (0x%08x) (%d)", i, cursor[0], cursor[1], cursor[1]);
            cursor += 2;
        }
    }

    void check_timed(void)
    {
        c_jm_work_unit_handle & work_unit_handle = job_manager_get_default_work_unit();
        assert_tag_debug_untracked_jul_11_2011(156, work_unit_handle.valid());

        {
            c_job timed_job;
            timed_job.setup(test_signature4, lbl_85395D14, 0, 0, 0);
            c_job_handle added_handle = work_unit_handle.add_job(timed_job, 4);
        }
        {
            c_job timed_job;
            timed_job.setup(test_signature4, lbl_85395D10, 1, 0, 0);
            c_job_handle added_handle = work_unit_handle.add_job(timed_job, 4);
        }
    }

    void check_dependency(void)
    {
        c_jm_work_unit_handle & work_unit_handle = job_manager_get_default_work_unit();
        assert_tag_debug_untracked_jul_11_2011(187, work_unit_handle.valid());

        long testval = 1;
        c_job jobs[5];
        c_job_handle out_handles[5];
        long param_values[5] = { 1, 0, 2, 0, 1 };

        for (unsigned long i = 0; i < 5; i++)
        {
            jobs[i].setup(
                test_signature,
                i + 2,
                100,
                param_values[i],
                reinterpret_cast<unsigned long>(&testval));
            out_handles[i] = work_unit_handle.add_job(jobs[i], 2);
        }

        work_unit_handle.a_depends_on_b(out_handles[4], out_handles[2]);
        work_unit_handle.a_depends_on_b(out_handles[2], out_handles[0]);

        for (unsigned long i = 0; i < 5; i++)
        {
            work_unit_handle.activate(out_handles[i]);
        }

        work_unit_handle.do_not_use_wait_until_all_work_done();

        long testvalcmp = 36;
        assert_tag_debug_untracked_jul_11_2011(225, testval == testvalcmp);
    }

    void check_dependency_already_executing(void)
    {
        c_jm_work_unit_handle & work_unit_handle = job_manager_get_default_work_unit();
        assert_tag_debug_untracked_jul_11_2011(237, work_unit_handle.valid());

        long testval = 1;
        c_job jobs[5];
        c_job_handle out_handles[5];
        long param_values[5] = { 1, 0, 2, 0, 1 };

        for (unsigned long i = 0; i < 5; i++)
        {
            jobs[i].setup(
                test_signature,
                i + 2,
                (i == 0) ? 0 : 100,
                param_values[i],
                reinterpret_cast<unsigned long>(&testval));
            out_handles[i] = work_unit_handle.add_job(jobs[i], (i == 0) ? 0 : 2);
        }

        work_unit_handle.a_depends_on_b(out_handles[4], out_handles[2]);
        work_unit_handle.a_depends_on_b(out_handles[2], out_handles[0]);

        for (unsigned long i = 1; i < 5; i++)
        {
            work_unit_handle.activate(out_handles[i]);
        }

        work_unit_handle.do_not_use_wait_until_all_work_done();

        long testvalcmp = 36;
        assert_tag_debug_untracked_jul_11_2011(275, testval == testvalcmp);
    }

    unsigned long find_in_list(unsigned long value, unsigned long * list, unsigned long start, unsigned long count)
    {
        unsigned long found_index = 0xFFFFFFFF;
        for (unsigned long index = start; index < start + count; index++)
        {
            if (list[index] == value)
            {
                found_index = index;
            }
        }
        return found_index;
    }

    void check_thrash(void)
    {
        for (unsigned long iteration = 0; iteration < 100; iteration++)
        {
            check_dependency_largescale<0, 2>();
            check_dependency_largescale<1, 2>();
        }
        mt_profiler_internal::start_frame();
        for (unsigned long iteration = 0; iteration < 100; iteration++)
        {
            mt_profiler_internal::start_frame();
            check_dependency_largescale<1, 0>();
        }
    }

    void check_add_from_job(void)
    {
        c_jm_work_unit_handle & work_unit_handle = job_manager_get_default_work_unit();
        assert_tag_debug_untracked_jul_11_2011(576, work_unit_handle.valid());

        c_job job(test_signature3, 1, 1, 1, 6);
        c_job_handle added_handle = work_unit_handle.add_job(job, 1);
        work_unit_handle.relinquish_until_done(added_handle);
    }
}

namespace IndexedTest
{
    void test_pool(void)
    {
        c_indexed_pool<int, 256> test_pool_obj;
        test_pool_obj.initialize();
        unsigned short handle = test_pool_obj.alloc_handle();
        int * element = test_pool_obj.get_element(handle);
        *element = 10;
        test_pool_obj.free_handle(handle);
        test_pool_obj.dispose();
    }

    void test_linked_list(void)
    {
        unsigned short checkdata[8] = { 4660, 4659, 4658, 4657, 4661, 4662, 4663, 4664 };
        {
            c_indexed_list<unsigned short, 32> list_a;
            list_a.initialize();
            list_a.push_front(4657);
            list_a.push_front(4658);
            list_a.push_front(4659);
            list_a.push_front(4660);
            list_a.push_back(4661);
            list_a.push_back(4662);
            list_a.push_back(4663);
            list_a.push_back(4664);

            for (unsigned short i = 0; i < 8; i++)
            {
                unsigned short data = list_a.pop_head();
                assert_tag_debug_untracked_jul_11_2011(657, data == checkdata[i]);
            }
            list_a.dispose();
        }

        {
            c_indexed_list<unsigned short, 32> list2;
            list2.initialize();
            list2.push_front(4657);
            list2.push_front(4658);
            list2.push_front(4659);
            list2.push_front(4660);
            list2.push_back(4661);
            list2.push_back(4662);
            list2.push_back(4663);
            list2.push_back(4664);

            c_indexed_list<unsigned short, 32>::const_iterator iter = list2.begin();
            c_indexed_list<unsigned short, 32>::const_iterator end_iter = list2.end();
            long i = 0;
            while (iter != end_iter)
            {
                unsigned short data = *iter;
                assert_tag_debug_untracked_jul_11_2011(690, data == checkdata[i]);
                ++iter;
                i++;
            }
            list2.clear();
            list2.dispose();
        }

        {
            c_indexed_list<unsigned short, 32> list_b;
            list_b.initialize();
            list_b.push_front(4657);
            list_b.push_front(4658);
            list_b.push_front(4659);
            list_b.push_front(4660);
            list_b.push_back(4661);
            list_b.push_back(4662);
            list_b.push_back(4663);
            list_b.push_back(4664);

            {
                c_indexed_list<unsigned short, 32>::iterator iter = list_b.begin();
                c_indexed_list<unsigned short, 32>::iterator end_iter = list_b.end();
                unsigned long i = 0;
                while (iter != end_iter)
                {
                    if (i == 3)
                    {
                        list_b.remove(iter);
                    }
                    ++iter;
                    i++;
                }
            }

            {
                c_indexed_list<unsigned short, 32>::iterator iter = list_b.begin();
                c_indexed_list<unsigned short, 32>::iterator end_iter = list_b.end();
                unsigned long i = 0;
                while (iter != end_iter)
                {
                    unsigned short data = *iter;
                    if (i >= 3)
                    {
                        assert_tag_debug_untracked_jul_11_2011(749, data == checkdata[i+1]);
                    }
                    ++iter;
                    i++;
                }
            }
            list_b.clear();
            list_b.dispose();
        }
    }
}

void job_manager_test_hook(void)
{
    IndexedTest::test_pool();
    IndexedTest::test_linked_list();
    JMTest::simple_runonce();
    JMTest::simple_run_many();
    JMTest::check_wait_single<0>();
    JMTest::check_wait_single<1>();
    JMTest::check_dependency();
    mt_profiler_internal::start_frame();
    JMTest::check_dependency_largescale<0, 2>();
    mt_profiler_internal::start_frame();
    JMTest::check_dependency_largescale<1, 2>();
    mt_profiler_internal::start_frame();
    JMTest::check_dependency_already_executing();
    mt_profiler_internal::start_frame();
    JMTest::check_thrash();
    mt_profiler_internal::start_frame();
    JMTest::check_add_from_job();
    mt_profiler_internal::start_frame();
    JMTest::check_timed();
    output_message("job manager test hook\n");
}
