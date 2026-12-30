package com.volvision.galvan.recomp

import android.animation.ValueAnimator
import android.content.Context
import android.media.AudioAttributes
import android.media.MediaPlayer
import android.media.SoundPool
import android.os.Handler
import android.os.Looper
import kotlin.random.Random

/** Sounds are soft low tones made for this app. Launcher music alternates randomly between the two Ben 10 themes with smooth crossfades. */
object Sfx {
    private var pool: SoundPool? = null
    private val ids = HashMap<String, Int>()
    private val pending = HashSet<Int>()
    private var music: MediaPlayer? = null
    private var nextMusic: MediaPlayer? = null
    private var fader: ValueAnimator? = null
    private var app: Context? = null
    private val ui = Handler(Looper.getMainLooper())
    private val tracks = intArrayOf(R.raw.music_classic, R.raw.music_alien_force)
    private var trackIdx = -1
    private var blending = false
    private var playingCustom = false
    private var active = false

    private val blendWatcher = object : Runnable {
        override fun run() {
            val m = music ?: return
            if (!active || playingCustom || blending) return
            try {
                if (m.isPlaying && m.duration > 4000) {
                    val rem = m.duration - m.currentPosition
                    if (rem in 1..2000) {
                        crossfadeToNext()
                        return
                    }
                }
            } catch (_: Throwable) {}
            ui.postDelayed(this, 350L)
        }
    }

    fun init(c: Context) {
        if (pool != null) return
        app = c.applicationContext
        val attrs = AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_GAME)
            .setContentType(AudioAttributes.CONTENT_TYPE_SONIFICATION).build()
        val p = SoundPool.Builder().setMaxStreams(1).setAudioAttributes(attrs).build()
        p.setOnLoadCompleteListener { sp, id, _ -> if (pending.remove(id)) play(sp, id) }
        val res = mapOf("tap" to R.raw.sfx_tap, "nav" to R.raw.sfx_nav, "toggle" to R.raw.sfx_toggle, "back" to R.raw.sfx_back,
            "play" to R.raw.sfx_play, "intro" to R.raw.sfx_intro, "ready" to R.raw.sfx_ready, "select" to R.raw.sfx_select)
        res.forEach { (k, v) -> ids[k] = p.load(app, v, 1) }
        pool = p
    }

    private fun volume(): Float = app?.let { if (GalvanConfig.bool(it, "sfx_on", true)) GalvanConfig.int(it, "sfx_vol", 70) / 100f else 0f } ?: 0f

    private fun play(sp: SoundPool, id: Int) { val v = volume(); if (v > 0f) sp.play(id, v, v, 1, 0, 1f) }

    private var lastAt = 0L
    private var lastStream = 0

    /** One sound at a time: fast taps cut the previous one instead of piling up and getting loud. */
    fun play(name: String) {
        val p = pool ?: return
        val id = ids[name] ?: return
        val v = volume()
        if (v <= 0f) return
        val now = android.os.SystemClock.uptimeMillis()
        if (now - lastAt < 90L && name != "ready" && name != "play") return
        lastAt = now
        if (lastStream != 0) p.stop(lastStream)
        lastStream = p.play(id, v, v, 1, 0, 1f)
        if (lastStream == 0 && name == "intro") pending.add(id)
    }

    private fun musicVolume(): Float = app?.let { GalvanConfig.int(it, "music_vol", 55) / 100f } ?: 0.55f

    private fun createTrackPlayer(ctx: Context, idx: Int): MediaPlayer? {
        val mp = MediaPlayer.create(ctx.applicationContext, tracks[idx % tracks.size]) ?: return null
        mp.isLooping = false
        mp.setVolume(0f, 0f)
        mp.setOnCompletionListener {
            if (active && music === mp && !blending) crossfadeToNext()
        }
        return mp
    }

    private fun crossfadeToNext() {
        val ctx = app ?: return
        if (!active || blending) return
        blending = true
        ui.removeCallbacks(blendWatcher)
        val old = music
        trackIdx = (trackIdx + 1) % tracks.size
        val incoming = createTrackPlayer(ctx, trackIdx)
        if (incoming == null) { blending = false; return }
        nextMusic = incoming
        try { incoming.start() } catch (_: Throwable) {}
        val targetVol = musicVolume()
        fader?.cancel()
        val a = ValueAnimator.ofFloat(0f, 1f).setDuration(1800L)
        var cancelled = false
        a.addUpdateListener {
            val t = it.animatedValue as Float
            try { old?.setVolume(targetVol * (1f - t), targetVol * (1f - t)) } catch (_: Throwable) {}
            try { incoming.setVolume(targetVol * t, targetVol * t) } catch (_: Throwable) {}
        }
        a.addListener(object : android.animation.AnimatorListenerAdapter() {
            override fun onAnimationCancel(animation: android.animation.Animator) { cancelled = true }
            override fun onAnimationEnd(animation: android.animation.Animator) {
                try { old?.stop(); old?.release() } catch (_: Throwable) {}
                if (!cancelled && active) {
                    music = incoming
                    nextMusic = null
                    blending = false
                    ui.postDelayed(blendWatcher, 500L)
                } else {
                    try { incoming.stop(); incoming.release() } catch (_: Throwable) {}
                    if (nextMusic === incoming) nextMusic = null
                    if (music === old) music = null
                    blending = false
                }
            }
        })
        fader = a
        a.start()
    }

    fun startMusic(c: Context) {
        init(c)
        if (!GalvanConfig.bool(c, "music_on", true)) { stopMusic(); return }
        active = true
        fader?.cancel()
        ui.removeCallbacks(blendWatcher)
        blending = false
        var m = music
        if (m == null) {
            val own = customMusic(c)
            if (own.exists()) {
                m = try { MediaPlayer().apply { setDataSource(own.path); prepare(); isLooping = true; setVolume(0f, 0f) } } catch (_: Exception) { null }
                playingCustom = (m != null)
            } else {
                playingCustom = false
            }
            if (m == null) {
                if (trackIdx < 0) trackIdx = Random.nextInt(tracks.size)
                m = createTrackPlayer(c, trackIdx) ?: return
            }
            music = m
        }
        try { if (!m.isPlaying) m.start() } catch (_: Throwable) {}
        fade(0f, musicVolume(), 900L, null)
        if (!playingCustom) ui.postDelayed(blendWatcher, 600L)
    }

    fun customMusic(c: Context) = java.io.File(c.filesDir, "music_user")

    fun applyVolume() {
        val v = musicVolume()
        try { music?.setVolume(v, v) } catch (_: Throwable) {}
    }

    private fun fade(from: Float, to: Float, ms: Long, end: (() -> Unit)?) {
        fader?.cancel()
        val a = ValueAnimator.ofFloat(from, to).setDuration(ms)
        var cancelled = false
        a.addUpdateListener { val v = it.animatedValue as Float; try { music?.setVolume(v, v) } catch (_: Exception) {} }
        a.addListener(object : android.animation.AnimatorListenerAdapter() {
            override fun onAnimationCancel(animation: android.animation.Animator) { cancelled = true }
            override fun onAnimationEnd(animation: android.animation.Animator) { if (!cancelled) end?.invoke() }
        })
        fader = a
        a.start()
    }

    fun pauseMusic() {
        active = false
        ui.removeCallbacks(blendWatcher)
        fader?.cancel()
        blending = false
        try { music?.pause() } catch (_: Exception) {}
        try { nextMusic?.stop(); nextMusic?.release() } catch (_: Exception) {}
        nextMusic = null
    }

    fun stopMusic(fadeMs: Long = 0L) {
        active = false
        ui.removeCallbacks(blendWatcher)
        blending = false
        try { nextMusic?.stop(); nextMusic?.release() } catch (_: Exception) {}
        nextMusic = null
        val m = music ?: return
        val kill = { try { m.stop(); m.release() } catch (_: Exception) {}; if (music === m) music = null }
        if (fadeMs <= 0L) { fader?.cancel(); kill() } else fade(musicVolume(), 0f, fadeMs, kill)
    }
}
