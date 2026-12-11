package com.nuvio.tv.core.player

import android.util.Log

/**
 * Minimal JNI binding to the unmodified upstream beta.5 dovi_bridge.cpp.
 * Keep the upstream fully qualified class and static method signatures so the
 * original native code needs no modification. Do not load the Legacy bridge.
 */
internal object DoviBridge {
    val available: Boolean by lazy {
        try {
            System.loadLibrary("dovi_bridge")
            nativeIsConversionPathReady().also {
                Log.i("nuvio-dovi", "Official bridge " + nativeGetBridgeVersion() + " ready=" + it)
            }
        } catch (error: LinkageError) {
            Log.e("nuvio-dovi", "Official native bridge unavailable", error)
            false
        }
    }

    fun processAnnexB(sample: ByteArray, length: Int, output: ByteArray): Long =
        nativeProcessVideoSample(sample, length, 0, 4, output, true, 2, 7, false, false, false)

    @JvmStatic private external fun nativeGetBridgeVersion(): String
    @JvmStatic private external fun nativeIsConversionPathReady(): Boolean
    @JvmStatic private external fun nativeProcessVideoSample(
        sample: ByteArray, sampleLen: Int, nalFormat: Int, nalLengthFieldLength: Int,
        outBuffer: ByteArray, convertDovi: Boolean, doviMode: Int, doviProfile: Int,
        stripDoviRpu: Boolean, stripHdr10Plus: Boolean, zeroDoviLevel5: Boolean
    ): Long
}
