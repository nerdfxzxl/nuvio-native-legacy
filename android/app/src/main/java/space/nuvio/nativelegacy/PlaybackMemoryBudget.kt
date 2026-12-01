package space.nuvio.nativelegacy

/**
 * Standard Java-heap memory budget matching the upstream NuvioTV tier
 * calculation, not its separate native performance allocator. All units MB
 * (binary megabytes, 1 MB = 1048576 bytes in the allocator).
 */
internal object PlaybackMemoryBudget {
    data class Device(val safeMb: Int, val maxChunkMb: Int) {
        val warningMb: Int get() = (safeMb * 1.25).toInt()
    }
    data class Plan(val bufferMb: Int, val chunkBytes: Int, val overheadMb: Int)
    fun device(maxHeapBytes: Long, physicalBytes: Long): Device {
        val reported = (maxHeapBytes / 1048576L).coerceAtLeast(1)
        val heap = if (reported >= 512 && physicalBytes in 1L until (1.15 * 1073741824L).toLong())
            reported / 2 else reported
        val low = heap < 512
        val raw = (heap * if (low) 0.65 else 0.85).toInt()
        val floor = minOf(100, (heap / 2).toInt()).coerceAtLeast(25)
        val safe = if (low) maxOf(floor, minOf(raw, (heap - 210).toInt())) else raw
        return Device(safe.coerceAtMost(heap.toInt().coerceAtLeast(1)), if (low) 16 else 128)
    }

    fun plan(device: Device, requestedMb: Int, kbps: Int, enabled: Boolean,
             count: Int, requestedChunkMb: Int): Plan {
        val safe = device.safeMb
        val minimum = minOf(25, safe)
        val slots = count.coerceIn(2, 6) + 2
        val selectedChunk = if (enabled) requestedChunkMb.coerceIn(1, device.maxChunkMb) else 0
        // Auto has an explicit bitrate-aware target; retain 50 MB on unknown
        // bitrates when it fits. Reduce HTTP chunks first for manual requests.
        val autoRoom = (safe - slots * selectedChunk).coerceAtLeast(minimum)
        val target = if (requestedMb > 0) requestedMb else
            maxOf(50L, kbps.coerceAtLeast(0).toLong() * 1000L * 30 / 8 / 1048576)
                .coerceAtMost(autoRoom.toLong()).toInt()
        val want = target.coerceIn(minimum, safe)
        val chunk = if (enabled) minOf(selectedChunk,
            ((safe - want) / slots).coerceAtLeast(1),
            ((safe - minimum) / slots).coerceAtLeast(0)) else 0
        val overhead = slots * chunk
        return Plan(minOf(want, (safe - overhead).coerceAtLeast(minimum)),
            chunk * 1048576, overhead)
    }
}
