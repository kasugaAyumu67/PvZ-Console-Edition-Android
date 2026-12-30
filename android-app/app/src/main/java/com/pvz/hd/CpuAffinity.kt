package com.pvz.hd

import android.os.Build
import android.util.Log
import java.io.File

/**
 * Keeps the game's threads off the slowest CPU cluster of the phone.
 *
 * Many phones have clusters of cores that run at different clocks (for example a few slow efficiency cores and a
 * group of fast ones). Left free, the scheduler moves the game's busy threads onto the slow cluster, and the fast
 * cores drop their clock while they wait (the perf log of 2026-12-08 showed the big cores going from 1800 MHz to
 * 798 MHz within seconds). This module reads each core's maximum clock from sysfs and leaves out the cores of the
 * lowest clock. A phone whose cores all run at one clock is not changed.
 *
 * The mask is applied by NativeBridge.setCpuMask to every thread that exists at the time. Threads the game creates
 * later inherit it from their creator, so the call happens before the game starts (GameActivity.onCreate).
 */
object CpuAffinity {
    private const val TAG = "PvZ"

    /** The CPU ids to keep, or null when the cores are alike or their clocks cannot be read. */
    fun fastCores(cores: Int = Runtime.getRuntime().availableProcessors()): List<Int>? {
        if (cores < 2) return null
        val clocks = (0 until cores).map { cpu -> maxKhz(cpu) ?: return null }
        val slowest = clocks.reduce { a, b -> minOf(a, b) }
        if (clocks.all { it == slowest }) return null
        return (0 until cores).filter { clocks[it] != slowest }
    }

    /** Applies the mask. Returns the threads changed, or -1 when nothing was changed. */
    fun apply(): Int {
        val fast = fastCores() ?: return -1
        val mask = fast.filter { it < 64 }.fold(0L) { acc, cpu -> acc or (1L shl cpu) }
        if (mask == 0L) return -1
        val changed = NativeBridge.setCpuMask(mask)
        Log.i(TAG, "cpu: threads kept on cores $fast (mask ${java.lang.Long.toHexString(mask)}), changed $changed")
        return changed
    }

    /** The maximum clock of each core in MHz, for the perf log ("?" when unknown). */
    fun maxMhzPerCore(cores: Int = Runtime.getRuntime().availableProcessors()): String =
        (0 until cores).joinToString(",", "[", "]") { cpu -> maxKhz(cpu)?.let { (it / 1000).toString() } ?: "?" }

    /** The SoC's name where Android reports it (API 31+); "?" otherwise. */
    fun socName(): String =
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.S) "${Build.SOC_MANUFACTURER} ${Build.SOC_MODEL}" else "?"

    private fun maxKhz(cpu: Int): Long? = runCatching {
        File("/sys/devices/system/cpu/cpu$cpu/cpufreq/cpuinfo_max_freq").readText().trim().toLong()
    }.getOrNull()
}
