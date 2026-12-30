package com.volvision.galvan.recomp

import android.content.Context
import android.os.Handler
import android.os.Looper
import org.json.JSONObject
import java.net.HttpURLConnection
import java.net.URL

/**
 * Optional update channel configured via Gradle properties:
 *   -PGALVAN_UPDATE_API_URL="https://..."
 *   -PGALVAN_UPDATE_STORE_URL="https://..."
 * Disabled by default in open-source builds (no network requests when empty).
 */
object UpdateChannel {
    var STORE_URL: String = ""
        private set
    private var API_URL: String = ""
    private fun loadConfig(c: Context) {
        if (API_URL.isEmpty()) API_URL = try { c.getString(R.string.galvan_update_api) } catch (_: Exception) { "" }
        if (STORE_URL.isEmpty()) STORE_URL = try { c.getString(R.string.galvan_update_store) } catch (_: Exception) { "" }
    }
    private const val CACHE_TTL_MS = 12L * 60L * 60L * 1000L

    fun isConfigured(): Boolean = API_URL.startsWith("https://")

    class Info(val latest: String, val notes: String, val url: String)
    enum class State { CHECKING, CURRENT, REQUIRED, OFFLINE }

    private fun prefs(c: Context) = c.getSharedPreferences("galvan_update_cache", Context.MODE_PRIVATE)

    fun currentVersion(c: Context): String = try {
        c.packageManager.getPackageInfo(c.packageName, 0).versionName ?: "0"
    } catch (_: Exception) { "0" }

    fun pending(c: Context): Info? {
        loadConfig(c)
        if (!isConfigured()) return null
        val p = prefs(c)
        val latest = p.getString("latest", null) ?: return null
        if (!isNewer(latest, currentVersion(c))) {
            p.edit().remove("latest").remove("notes").remove("url").apply()
            return null
        }
        return Info(latest, p.getString("notes", "") ?: "", p.getString("url", STORE_URL) ?: STORE_URL)
    }

    fun check(c: Context, force: Boolean = false, done: (State, Info?) -> Unit) {
        loadConfig(c)
        val main = Handler(Looper.getMainLooper())
        if (!isConfigured()) {
            main.post { done(State.CURRENT, null) }
            return
        }
        val app = c.applicationContext
        val curVer = currentVersion(app)
        val p = prefs(app)

        if (!force) {
            val cachedPending = pending(app)
            if (cachedPending != null) {
                main.post { done(State.REQUIRED, cachedPending) }
                return
            }
            val checkedVer = p.getString("checked_ver", "") ?: ""
            val checkedAt = p.getLong("checked_at", 0L)
            if (checkedVer == curVer && (System.currentTimeMillis() - checkedAt) < CACHE_TTL_MS) {
                main.post { done(State.CURRENT, null) }
                return
            }
        }

        Thread {
            var state = State.OFFLINE
            try {
                val conn = URL(API_URL).openConnection() as HttpURLConnection
                conn.requestMethod = "GET"
                conn.setRequestProperty("Accept", "application/json")
                conn.connectTimeout = 7000
                conn.readTimeout = 7000
                if (conn.responseCode == 200) {
                    val json = JSONObject(conn.inputStream.bufferedReader().use { it.readText() })
                    val latest = json.optString("latestVersion", curVer).trim()
                    val notes = json.optString("whatsNew", "")
                    var url = json.optString("storeUrl", STORE_URL)
                    if (!url.startsWith("https://")) url = STORE_URL
                    val now = System.currentTimeMillis()
                    if (isNewer(latest, curVer)) {
                        p.edit()
                            .putString("latest", latest)
                            .putString("notes", notes)
                            .putString("url", url)
                            .putString("checked_ver", curVer)
                            .putLong("checked_at", now)
                            .apply()
                        state = State.REQUIRED
                    } else {
                        p.edit()
                            .remove("latest").remove("notes").remove("url")
                            .putString("checked_ver", curVer)
                            .putLong("checked_at", now)
                            .apply()
                        state = State.CURRENT
                    }
                }
                conn.disconnect()
            } catch (_: Exception) {}
            main.post { done(state, pending(app)) }
        }.start()
    }

    fun isNewer(latest: String, current: String): Boolean {
        val a = latest.trim().removePrefix("v").removePrefix("V").split('.', '-')
        val b = current.trim().removePrefix("v").removePrefix("V").split('.', '-')
        for (i in 0 until maxOf(a.size, b.size)) {
            val x = a.getOrNull(i)?.filter { it.isDigit() }?.toLongOrNull() ?: 0L
            val y = b.getOrNull(i)?.filter { it.isDigit() }?.toLongOrNull() ?: 0L
            if (x != y) return x > y
        }
        return false
    }
}
