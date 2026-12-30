package com.volvision.galvan.recomp

import android.content.Context
import android.net.Uri
import org.json.JSONArray
import java.io.File
import java.io.FileOutputStream
import java.net.HttpURLConnection
import java.net.URL
import java.util.zip.ZipInputStream

/**
 * Universal Adreno / Turnip Vulkan GPU driver manager:
 *  - Fetches 30+ live usable drivers from K11MCH1/AdrenoToolsDrivers, StevenMXZ/Adreno-Tools-Drivers,
 *    and Weab-chan/freedreno_turnip-CI
 *  - Automatic mirror fallback if github.com DNS is blocked on mobile networks
 *  - One-tap download, automatic .zip -> .so extraction, and instant auto-apply
 *  - Custom .zip / .so import from device storage
 */
object GpuDriverManager {
    data class DriverEntry(
        val id: String,
        val name: String,
        val tag: String,
        val url: String,
        val note: String
    )

    /** Curated universal Adreno 6xx / 7xx / 8xx driver library (enriched automatically with 30+ live GitHub releases). */
    val curatedLibrary: List<DriverEntry> = listOf(
        DriverEntry("turnip_25_3_0_r3", "Mesa Turnip v25.3.0 R3 Auto", "v25.3.0-rc.03",
            "https://github.com/K11MCH1/AdrenoToolsDrivers/releases/download/v25.3.0-rc.03/Turnip_v25.3.0_R3_Auto.zip",
            "Recommended · New Autotuner · Universal Adreno"),
        DriverEntry("turnip_26_0_0_rc08", "Mesa Turnip v26.0.0 RC8", "v26.0.0-rc08",
            "https://github.com/K11MCH1/AdrenoToolsDrivers/releases/download/v26.0.0-rc08/Turnip_v26.0.0_R8.zip",
            "Latest Mesa Vulkan 1.4 · Universal Adreno"),
        DriverEntry("turnip_25_2_0_r5", "Mesa Turnip v25.2.0 R5", "v25.2.0-rc.05",
            "https://github.com/K11MCH1/AdrenoToolsDrivers/releases/download/v25.2.0-rc.05/Turnip_v25.2.0_R5.zip",
            "High FPS · Stable UE5 Vulkan"),
        DriverEntry("turnip_25_1_0_r2", "Mesa Turnip v25.1.0 R2", "v25.1.0_r2",
            "https://github.com/K11MCH1/AdrenoToolsDrivers/releases/download/v25.1.0_r2/turnip_v25.1.0_R2.zip",
            "Balanced · Adreno 6xx / 7xx"),
        DriverEntry("turnip_25_0_0_r8", "Mesa Turnip v25.0.0 R8", "v25.0.0_r8",
            "https://github.com/K11MCH1/AdrenoToolsDrivers/releases/download/v25.0.0_r8/turnip_v25.0.0_R8.zip",
            "Proven Stable · Adreno 6xx / 7xx"),
        DriverEntry("turnip_24_3_0_r9v2", "Mesa Turnip v24.3.0 R9v2", "v24.3.0_r9v2",
            "https://github.com/K11MCH1/AdrenoToolsDrivers/releases/download/v24.3.0_r9v2/turnip-24.3.0.adpkg_R9v2.zip",
            "Classic Stable · Wide Device Compatibility"),
        DriverEntry("turnip_24_3_0_r2", "Mesa Turnip v24.3.0 R2", "v24.3.0_r2",
            "https://github.com/K11MCH1/AdrenoToolsDrivers/releases/download/v24.3.0_r2/turnip_v24.3.0_R2.zip",
            "Legacy Stable · Universal Adreno 6xx / 7xx"),
        DriverEntry("qualcomm_v849", "Qualcomm Adreno v849", "v849",
            "https://github.com/K11MCH1/AdrenoToolsDrivers/releases/download/v849/Qualcomm_v849.zip",
            "Official Qualcomm · Adreno 8xx / Elite"),
        DriverEntry("qualcomm_v842", "Qualcomm Adreno v842.6", "v842.6",
            "https://github.com/K11MCH1/AdrenoToolsDrivers/releases/download/v842.6/Qualcomm_v842.6.zip",
            "Official Qualcomm · High Stability"),
        DriverEntry("qualcomm_v840", "Qualcomm Adreno v840", "v840",
            "https://github.com/K11MCH1/AdrenoToolsDrivers/releases/download/v840/Qualcomm_v840.zip",
            "Official Qualcomm · Universal Adreno"),
        DriverEntry("qualcomm_v837", "Qualcomm Adreno v837", "v837",
            "https://github.com/K11MCH1/AdrenoToolsDrivers/releases/download/v837/Qualcomm_v837.zip",
            "Official Qualcomm · Low Latency Vulkan"),
        DriverEntry("qualcomm_v819", "Qualcomm Adreno v819.1", "v819.1",
            "https://github.com/K11MCH1/AdrenoToolsDrivers/releases/download/v819.1/Qualcomm_v819.1.zip",
            "Official Qualcomm · Adreno 6xx / 7xx")
    )

    @Volatile var liveLibrary: List<DriverEntry> = curatedLibrary
    @Volatile var liveLoaded = false

    fun driversDir(c: Context): File = File(c.filesDir, "gpu_drivers").apply { mkdirs() }

    fun activeId(c: Context): String = GalvanConfig.prefs(c).getString("gpu_driver_id", "system") ?: "system"
    fun activeName(c: Context): String = GalvanConfig.prefs(c).getString("gpu_driver_name", "System Default (Stock GPU)") ?: "System Default (Stock GPU)"
    fun activeSourceLabel(c: Context): String {
        val id = activeId(c)
        return when {
            id == "system" -> "System Default Driver"
            id.startsWith("custom_") -> "Imported Custom Driver"
            else -> "Online Driver Library"
        }
    }
    fun activeSoPath(c: Context): String {
        val p = GalvanConfig.prefs(c).getString("gpu_driver_path", "") ?: ""
        return if (p.isNotEmpty() && File(p).exists()) p else ""
    }

    fun selectSystemDefault(c: Context) {
        GalvanConfig.prefs(c).edit()
            .putString("gpu_driver_id", "system")
            .putString("gpu_driver_name", "System Default (Stock GPU)")
            .putString("gpu_driver_path", "")
            .apply()
    }

    fun selectInstalled(c: Context, id: String, name: String, soFile: File) {
        GalvanConfig.prefs(c).edit()
            .putString("gpu_driver_id", id)
            .putString("gpu_driver_name", name)
            .putString("gpu_driver_path", soFile.absolutePath)
            .apply()
    }

    fun installedSoFor(c: Context, id: String): File? {
        val dir = File(driversDir(c), id)
        if (!dir.isDirectory) return null
        return dir.listFiles()?.firstOrNull { it.isFile && it.name.endsWith(".so", ignoreCase = true) }
    }

    /** Fetches 30+ live usable releases from K11MCH1, StevenMXZ, and Weab-chan GitHub repos. */
    fun fetchOnlineLibrary(onDone: (List<DriverEntry>) -> Unit) {
        Thread {
            val out = mutableListOf<DriverEntry>()
            val seen = HashSet<String>()
            val repos = listOf(
                "K11MCH1/AdrenoToolsDrivers" to "Kimchi",
                "StevenMXZ/Adreno-Tools-Drivers" to "StevenMXZ",
                "The412Banner/Turnip-Nightly" to "Banner",
                "whitebelyash/freedreno_turnip-CI" to "Whitebelyash",
                "Weab-chan/freedreno_turnip-CI" to "Turnip CI"
            )
            for ((repo, label) in repos) {
                try {
                    val conn = (URL("https://api.github.com/repos/$repo/releases?per_page=15").openConnection() as HttpURLConnection).apply {
                        connectTimeout = 7000
                        readTimeout = 10000
                        setRequestProperty("Accept", "application/vnd.github+json")
                        setRequestProperty("User-Agent", "GalvanAndroidLauncher")
                    }
                    if (conn.responseCode == 200) {
                        val body = conn.inputStream.bufferedReader().use { it.readText() }
                        val arr = JSONArray(body)
                        for (i in 0 until arr.length()) {
                            val rel = arr.getJSONObject(i)
                            val tag = rel.optString("tag_name", "")
                            val rname = rel.optString("name", tag).ifEmpty { tag }
                            val assets = rel.optJSONArray("assets") ?: continue
                            var addedForRelease = 0
                            for (j in 0 until assets.length()) {
                                val a = assets.getJSONObject(j)
                                val aname = a.optString("name", "")
                                val dl = a.optString("browser_download_url", "")
                                if (!aname.endsWith(".zip", ignoreCase = true) || dl.isEmpty()) continue
                                if (aname.contains("fetcher", ignoreCase = true) || aname.contains("apk", ignoreCase = true)) continue
                                val id = "${label.lowercase()}_${tag}_${aname}".replace(Regex("[^a-zA-Z0-9._-]"), "_")
                                if (!seen.add(id)) continue
                                val cleanTitle = aname.removeSuffix(".zip").replace('_', ' ')
                                out.add(DriverEntry(id, cleanTitle, tag, dl, "$label · $rname"))
                                addedForRelease++
                                if (addedForRelease >= 2) break
                            }
                            if (out.size >= 40) break
                        }
                    }
                    conn.disconnect()
                } catch (_: Throwable) {}
            }
            if (out.isNotEmpty()) {
                liveLibrary = out
                liveLoaded = true
            }
            onDone(liveLibrary)
        }.start()
    }

    private fun openWithMirrors(rawUrl: String): HttpURLConnection? {
        val candidates = listOf(
            rawUrl,
            "https://ghfast.top/$rawUrl",
            "https://gh-proxy.com/$rawUrl"
        )
        for (startUrl in candidates) {
            try {
                var urlStr = startUrl
                var hops = 0
                while (hops < 6) {
                    val conn = (URL(urlStr).openConnection() as HttpURLConnection).apply {
                        connectTimeout = 10000
                        readTimeout = 25000
                        instanceFollowRedirects = true
                        setRequestProperty("User-Agent", "GalvanAndroidLauncher")
                    }
                    val code = conn.responseCode
                    if (code in 301..308) {
                        val loc = conn.getHeaderField("Location")
                        conn.disconnect()
                        if (loc.isNullOrEmpty()) break
                        urlStr = loc
                        hops++
                        continue
                    }
                    if (code == 200) return conn
                    conn.disconnect()
                    break
                }
            } catch (_: Throwable) {}
        }
        return null
    }

    /** Downloads a driver .zip with live percentage progress, extracts .so, and auto-applies immediately. */
    fun downloadAndApply(
        c: Context,
        entry: DriverEntry,
        onProgress: (Int, String) -> Unit,
        onComplete: (Boolean, String) -> Unit
    ) {
        Thread {
            try {
                installedSoFor(c, entry.id)?.let { existing ->
                    onProgress(85, "Setting up ${entry.name}...")
                    selectInstalled(c, entry.id, entry.name, existing)
                    onProgress(100, "Applied ${entry.name}")
                    onComplete(true, "Applied ${entry.name}")
                    return@Thread
                }
                onProgress(5, "Connecting to driver server...")
                val tmpZip = File(c.cacheDir, "drv_${entry.id}.zip")
                val conn = openWithMirrors(entry.url)
                if (conn == null) {
                    onComplete(false, "Network offline or GitHub unreachable — check internet or use Import .zip/.so")
                    return@Thread
                }
                val total = conn.contentLengthLong
                onProgress(10, "Downloading ${entry.name}...")
                conn.inputStream.use { inp ->
                    FileOutputStream(tmpZip).use { out ->
                        val buf = ByteArray(16384)
                        var readTotal = 0L
                        var lastPct = 10
                        while (true) {
                            val n = inp.read(buf)
                            if (n <= 0) break
                            out.write(buf, 0, n)
                            readTotal += n
                            val pct = if (total > 0L) (10 + (readTotal * 65L / total).toInt()).coerceIn(10, 75)
                                      else (10 + ((readTotal / 65536L).toInt().coerceAtMost(65)))
                            if (pct != lastPct) {
                                lastPct = pct
                                val kb = readTotal / 1024L
                                val detail = if (total > 0L) "$kb KB / ${total / 1024L} KB" else "$kb KB"
                                onProgress(pct, "Downloading ${entry.name}... ($detail)")
                            }
                        }
                    }
                }
                conn.disconnect()

                onProgress(80, "Extracting Vulkan driver...")
                val destDir = File(driversDir(c), entry.id).apply {
                    deleteRecursively()
                    mkdirs()
                }
                val soFile = extractSoFromZip(tmpZip, destDir)
                tmpZip.delete()
                if (soFile == null) {
                    destDir.deleteRecursively()
                    onComplete(false, "No Vulkan .so driver found inside zip")
                    return@Thread
                }
                onProgress(92, "Setting up & applying driver...")
                soFile.setReadable(true, false)
                soFile.setExecutable(true, false)
                selectInstalled(c, entry.id, entry.name, soFile)
                onProgress(100, "Ready · ${entry.name}")
                onComplete(true, "Downloaded & applied ${entry.name}")
            } catch (t: Throwable) {
                onComplete(false, "Download error: ${t.message ?: "check internet"}")
            }
        }.start()
    }

    /** Imports a user-picked .zip or .so file and auto-applies it immediately. */
    fun importFromUri(c: Context, uri: Uri, displayName: String): Pair<Boolean, String> {
        return try {
            val clean = displayName.ifBlank { "Custom_Driver" }
            val id = "custom_${System.currentTimeMillis()}"
            val destDir = File(driversDir(c), id).apply { mkdirs() }
            val soFile: File? = if (clean.endsWith(".so", ignoreCase = true)) {
                val out = File(destDir, clean)
                c.contentResolver.openInputStream(uri)!!.use { inp ->
                    FileOutputStream(out).use { o -> inp.copyTo(o) }
                }
                out
            } else {
                val tmpZip = File(c.cacheDir, "import_drv.zip")
                c.contentResolver.openInputStream(uri)!!.use { inp ->
                    FileOutputStream(tmpZip).use { o -> inp.copyTo(o) }
                }
                val f = extractSoFromZip(tmpZip, destDir)
                tmpZip.delete()
                f
            }
            if (soFile == null || !soFile.exists()) {
                destDir.deleteRecursively()
                return false to "No Vulkan .so driver found in file"
            }
            soFile.setReadable(true, false)
            soFile.setExecutable(true, false)
            val label = clean.removeSuffix(".zip").removeSuffix(".so").replace('_', ' ')
            selectInstalled(c, id, "Custom · $label", soFile)
            true to "Imported & applied $label"
        } catch (t: Throwable) {
            false to "Import failed: ${t.message ?: "unreadable file"}"
        }
    }

    private fun extractSoFromZip(zipFile: File, destDir: File): File? {
        var found: File? = null
        ZipInputStream(zipFile.inputStream().buffered()).use { zis ->
            var ze = zis.nextEntry
            while (ze != null) {
                if (!ze.isDirectory && ze.name.endsWith(".so", ignoreCase = true)) {
                    val baseName = File(ze.name).name
                    val out = File(destDir, baseName)
                    FileOutputStream(out).use { o -> zis.copyTo(o) }
                    if (found == null || baseName.contains("vulkan", ignoreCase = true)) {
                        found = out
                    }
                }
                zis.closeEntry()
                ze = zis.nextEntry
            }
        }
        return found
    }
}
