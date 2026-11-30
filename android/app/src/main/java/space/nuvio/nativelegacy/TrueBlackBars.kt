package space.nuvio.nativelegacy

/** Conservative symmetric encoded bars; dimensions in source permille. */
internal object TrueBlackBars {
    const val WIDTH = 120
    const val HEIGHT = 180
    data class Bars(val side: Int, val vertical: Int) {
        fun packed(): Int = side or (vertical shl 16)
    }
    val NONE = Bars(0, 0)
    private fun luma(p: Int) =
        (54 * ((p ushr 16) and 255) + 183 * ((p ushr 8) and 255) + 19 * (p and 255)) shr 8

    fun detect(pixels: IntArray, width: Int, height: Int): Bars? {
        if (width < 16 || height < 16 || pixels.size != width * height) return null
        fun darkLine(pos: Int, horizontal: Boolean): Boolean {
            val length = if (horizontal) width else height
            // A single bright pixel may be a subtitle or actual picture.
            for (i in 0 until length)
                if (luma(pixels[if (horizontal) pos * width + i else i * width + pos]) > 22) return false
            return true
        }
        fun edge(horizontal: Boolean, reverse: Boolean): Int {
            val size = if (horizontal) height else width
            var k = 0
            while (k < size * 35 / 100 && darkLine(if (reverse) size - 1 - k else k, horizontal)) k++
            return k
        }
        var lit = 0
        val area = (width - 2 * (width / 4)) * (height - 2 * (height / 4))
        for (y in height / 4 until height - height / 4)
            for (x in width / 4 until width - width / 4)
                if (luma(pixels[y * width + x]) >= 52) lit++
        if (lit < maxOf(8, area / 12)) return null
        fun pair(a: Int, b: Int, size: Int): Int {
            if (a < 3 || b < 3 || kotlin.math.abs(a - b) > maxOf(2, size / 50)) return 0
            // One sample safety margin avoids covering interpolated picture.
            return ((minOf(a, b) - 1) * 1000 / size).coerceIn(0, 350)
        }
        return Bars(pair(edge(false, false), edge(false, true), width),
            pair(edge(true, false), edge(true, true), height))
    }

    class Tracker {
        var bars = NONE
            private set
        private var candidate = NONE
        private var streak = 0
        fun reset() { bars = NONE; candidate = NONE; streak = 0 }
        fun sample(next: Bars?): Bars {
            if (next == null) { candidate = NONE; streak = 0; return bars }
            bars = Bars(minOf(bars.side, next.side), minOf(bars.vertical, next.vertical))
            if (kotlin.math.abs(candidate.side - next.side) <= 10 &&
                kotlin.math.abs(candidate.vertical - next.vertical) <= 10) {
                candidate = Bars(minOf(candidate.side, next.side), minOf(candidate.vertical, next.vertical))
                streak++
            } else { candidate = next; streak = 1 }
            if (streak >= 4) bars = candidate
            return bars
        }
    }
}
