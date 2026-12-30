package com.volvision.galvan.recomp

import android.app.Activity
import android.content.Intent
import android.graphics.Color
import android.os.Build
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.os.PerformanceHintManager
import android.os.Process
import android.view.Gravity
import android.view.Surface
import android.graphics.SurfaceTexture
import android.view.TextureView
import android.view.View
import android.view.WindowInsets
import android.view.WindowInsetsController
import android.view.WindowManager
import android.widget.FrameLayout
import android.widget.LinearLayout
import android.widget.Toast
import kotlin.math.max
import kotlin.math.min
import kotlin.math.roundToInt

class NativePlayActivity : Activity(), TextureView.SurfaceTextureListener, InputSink {
    companion object {
        init { try { System.loadLibrary("galvan_jit") } catch (_: Throwable) {}; System.loadLibrary("galvan_native") }
        @Volatile var engineRunning = false
        @Volatile private var gameShown = false
        @Volatile private var execTid = 0
        var sharedExecThread: Thread? = null
        /* The engine's Vulkan surface is built on this texture. It lives as long as the process, so
         * leaving the app does not take the surface away: the engine just waits for frames to be shown again. */
        private var keptTexture: SurfaceTexture? = null
        private var keptSurface: Surface? = null
    }

    external fun nativeOnSurfaceReady(surface: Surface?, width: Int, height: Int, exePath: String?): String
    external fun nativeStepExecution(maxInsns: Int): String
    external fun nativePollStatus(): String
    external fun nativePollIatCount(): Long
    external fun nativeDumpHang(reason: String)
    external fun nativeRenderFrame(phase: Float)
    external fun nativeSetGamepad(buttons: Int, lt: Int, rt: Int)
    external fun nativeSetKey(vk: Int, down: Boolean)
    external fun nativeSetStick(lx: Int, ly: Int, rx: Int, ry: Int)
    external fun nativeSetMouse(action: Int, x: Int, y: Int, viewW: Int, viewH: Int, button: Int)
    external fun nativeMouseButton(button: Int, down: Boolean)
    external fun nativeLook(dx: Int, dy: Int)
    external fun nativeConfigure(inputMode: Int, extraCmdline: String?, aniso: Int, lodBias: Float, vsync: Boolean): Int
    external fun nativeSetFpsCap(cap: Int)
    external fun nativeFlushPipelineCache()
    external fun nativeSetAudioMute(muted: Boolean)
    external fun nativeSetVulkanDriver(path: String?)
    external fun nativeSetAutoSkip(enabled: Boolean)
    external fun nativeGetFrameTimeMs(): Float
    external fun nativeGetOutputPresentCount(): Long
    external fun nativeSetAdrenoToolsDirs(hookDir: String?, tmpDir: String?)
    external fun nativeSetFrameGen(enabled: Boolean)
    external fun nativePadPolls(): Int
    external fun nativeSetInputMode(mode: Int)
    external fun nativePollCutscene(): String?

    @Volatile private var rendering = false
    private var renderThread: Thread? = null
    private lateinit var root: FrameLayout
    private lateinit var screen: TextureView
    private lateinit var controls: ControlsView
    private lateinit var perf: FpsView
    private lateinit var menuScrim: View
    private lateinit var menu: LinearLayout
    private var loading: LoadingView? = null
    private var editor: View? = null
    private var exitConfirmOverlay: View? = null
    private var cutsceneOverlay: FrameLayout? = null
    private var cutscenePlayer: android.media.MediaPlayer? = null
    private var lastCutscenePath: String = ""
    private var lastCutsceneAt: Long = 0L
    private var exePath = GalvanConfig.DEFAULT_EXE
    private var renderW = 1356
    private var renderH = 610
    private val ui = Handler(Looper.getMainLooper())
    private var lookRestX = 0f
    private var lookRestY = 0f
    private var hint: PerformanceHintManager.Session? = null

    // ---------------- InputSink ----------------
    override fun key(vk: Int, down: Boolean) = nativeSetKey(vk, down)
    override fun gamepad(buttons: Int, lt: Int, rt: Int) = nativeSetGamepad(buttons, lt, rt)
    override fun sticks(lx: Int, ly: Int, rx: Int, ry: Int) = nativeSetStick(lx, ly, rx, ry)
    override fun mouseButton(button: Int, down: Boolean) = nativeMouseButton(button, down)

    override fun look(dx: Float, dy: Float) {
        // screen pixels to game pixels, keeping the fraction for slow swipes
        val k = renderW / max(1, controls.width).toFloat() * 1.6f
        lookRestX += dx * k; lookRestY += dy * k
        val ix = lookRestX.toInt(); val iy = lookRestY.toInt()
        if (ix != 0 || iy != 0) { lookRestX -= ix; lookRestY -= iy; nativeLook(ix, iy) }
    }

    override fun click(x: Float, y: Float) {
        val w = max(1, controls.width); val h = max(1, controls.height)
        val ix = x.toInt(); val iy = y.toInt()
        nativeSetMouse(2, ix, iy, w, h, 0)                 // hover
        ui.postDelayed({
            nativeSetMouse(0, ix, iy, w, h, 0)             // down
            ui.postDelayed({ nativeSetMouse(1, ix, iy, w, h, 0) }, 130L)
        }, 40L)
    }

    override fun hover(x: Float, y: Float) =
        nativeSetMouse(2, x.toInt(), y.toInt(), max(1, controls.width), max(1, controls.height), 0)

    override fun touchMouse(action: Int, x: Float, y: Float) =
        nativeSetMouse(action, x.toInt(), y.toInt(), max(1, controls.width), max(1, controls.height), 0)

    override fun menu() {
        Sfx.play("nav")
        if (menu.visibility == View.VISIBLE) closeMenu() else openMenu()
    }

    // ---------------- lifecycle ----------------
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        Sfx.init(this)
        exePath = intent.getStringExtra("exe_path") ?: GalvanConfig.exePath(this)
        window.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
        window.attributes = window.attributes.apply {
            layoutInDisplayCutoutMode = WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES
            if (GalvanConfig.bool(this@NativePlayActivity, "high_hz", true)) {
                @Suppress("DEPRECATION")
                windowManager.defaultDisplay.supportedModes.maxByOrNull { it.refreshRate }?.let { preferredDisplayModeId = it.modeId }
            }
        }

        val dm = android.util.DisplayMetrics()
        @Suppress("DEPRECATION") windowManager.defaultDisplay.getRealMetrics(dm)
        val size = GalvanConfig.renderSize(this, max(dm.widthPixels, dm.heightPixels), min(dm.widthPixels, dm.heightPixels))
        renderW = size.first; renderH = size.second

        applyLiveSettings()
        if (!EngineState.booted) {
            gameShown = false
            GalvanConfig.writeEngineConfig(this, renderW, renderH)
        }

        root = FrameLayout(this).apply { setBackgroundColor(Color.BLACK) }
        screen = TextureView(this).apply { surfaceTextureListener = this@NativePlayActivity }
        root.addView(screen, match())
        controls = ControlsView(this, this)
        controls.hideAll = GalvanConfig.bool(this, "hide_controls", false)
        root.addView(controls, match())

        perf = FpsView(this).apply { visibility = View.GONE }
        root.addView(perf, FrameLayout.LayoutParams(-2, -2, Gravity.TOP or Gravity.START).apply { setMargins(Ui.dpi(this@NativePlayActivity, 72f), Ui.dpi(this@NativePlayActivity, 10f), 0, 0) })

        menuScrim = View(this).apply {
            setBackgroundColor(Color.parseColor("#99040B07"))
            visibility = View.GONE
            isClickable = true
            setOnClickListener { Sfx.play("back"); closeMenu() }
        }
        root.addView(menuScrim, match())
        menu = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setBackgroundColor(Color.parseColor("#F507130B"))
            setPadding(Ui.dpi(context, 18f), Ui.dpi(context, 14f), Ui.dpi(context, 18f), Ui.dpi(context, 14f))
            visibility = View.GONE
            isClickable = true
        }
        root.addView(menu, FrameLayout.LayoutParams(Ui.dpi(this, 420f), -1, Gravity.START))

        if (!gameShown) {
            val view = LoadingView(this, "Loading...") { showGame() }
            loading = view
            root.addView(view, match())
            Sfx.startMusic(this)
        }
        setContentView(root)
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU) {
            onBackInvokedDispatcher.registerOnBackInvokedCallback(android.window.OnBackInvokedDispatcher.PRIORITY_DEFAULT) {
                handleBack()
            }
        }
        immersive()
    }

    private fun match() = FrameLayout.LayoutParams(-1, -1)

    private var autoPad = false

    private fun effectiveMode(): Int {
        val m = GalvanConfig.int(this, "input_mode", GalvanConfig.MODE_AUTO)
        return if (m != GalvanConfig.MODE_AUTO) m else if (autoPad) GalvanConfig.MODE_PAD else GalvanConfig.MODE_KBM
    }

    private fun applyLiveSettings() {
        val extra = GalvanConfig.cmdline(this, renderW, renderH)
        nativeConfigure(effectiveMode(), extra,
            GalvanConfig.gfx(this, "g_aniso"), GalvanConfig.int(this, "g_lod", 0) / 100f, GalvanConfig.bool(this, "g_vsync", false))
        nativeSetAdrenoToolsDirs(applicationInfo.nativeLibraryDir, cacheDir.absolutePath)
        nativeSetVulkanDriver(GpuDriverManager.activeSoPath(this))
        nativeSetAudioMute(!gameShown)
        nativeSetFpsCap(GalvanConfig.gfx(this, "g_fps"))
        nativeSetFrameGen(GalvanConfig.bool(this, "g_fg_2x", true))
        nativeSetAutoSkip(false) // blind presses could hit a menu entry; see lookForWarning()
    }

    @Volatile private var pictureSeen = false
    @Volatile private var warningUp = false
    @Volatile private var autoModeDone = false
    private var warningPresses = 0
    private var menuPresses = 0
    private var modePresses = 0
    private var gameplayFrames = 0
    private var firstGameplayAt = 0L
    @Volatile private var stagePercent = 1f
    private var lastPressAt = 0L
    private var shownAt = 0L

    /** Keyboard confirm pulse (no Gamepad A so UE5 UMG never hides/locks mouse clicks). */
    private fun pulseKeys(withTab: Boolean = false) {
        if (withTab) {
            nativeSetKey(0x09, true)   // VK_TAB
            ui.postDelayed({ nativeSetKey(0x09, false) }, 40L)
        }
        ui.postDelayed({
            nativeSetKey(0x0D, true)   // VK_RETURN
            nativeSetKey(0x20, true)   // VK_SPACE
            ui.postDelayed({
                nativeSetKey(0x0D, false)
                nativeSetKey(0x20, false)
            }, 60L)
        }, if (withTab) 70L else 0L)
    }

    @Volatile private var onMenuScreen = true

    /** v11.5.2: Universal pixel-tracked PLAY + mode-card hooks, zero 99% trap, 100% hidden behind LoadingView. */
    private fun lookForWarning() {
        if (autoModeDone) return
        if (!GalvanConfig.bool(this, "auto_skip_intro", true)) { pictureSeen = true; warningUp = false; onMenuScreen = false; autoModeDone = true; return }
        val now = System.currentTimeMillis()
        if (shownAt > 0 && now - shownAt > 45_000) { autoModeDone = true; return }
        val small = try { screen.getBitmap(320, 144) } catch (_: Throwable) { null }
        if (small == null) return
        val px = IntArray(320 * 144)
        small.getPixels(px, 0, 320, 0, 0, 320, 144)
        small.recycle()
        val scr = WarningSkip.classify(px, 320, 144)
        if (scr != WarningSkip.Screen.BLACK) pictureSeen = true
        warningUp = (scr == WarningSkip.Screen.NOTICE)
        onMenuScreen = (scr != WarningSkip.Screen.GAMEPLAY)
        val startMode = GalvanConfig.int(this, "start_mode", 3)
        // Wait until 3D gameplay is genuinely loaded & settled (16+ frames & 2.0s) before hitting 99% -> 100%
        if (scr == WarningSkip.Screen.GAMEPLAY) {
            if (firstGameplayAt == 0L) firstGameplayAt = now
            gameplayFrames++
            val settleFrac = min(1f, (now - firstGameplayAt) / 2000f)
            val frameFrac = min(1f, gameplayFrames / 16f)
            val p = 86f + 12f * min(settleFrac, frameFrac) // 86% -> 98% smoothly
            if (p > stagePercent) stagePercent = p
            if (gameplayFrames >= 16 && (now - firstGameplayAt) >= 2000L) {
                stagePercent = 99f
                onMenuScreen = false
                autoModeDone = true
                return
            }
            return
        } else {
            gameplayFrames = 0
            firstGameplayAt = 0L
        }
        if (now - lastPressAt < 320L) return
        val cw = max(1, controls.width).toFloat()
        val ch = max(1, controls.height).toFloat()
        when (scr) {
            WarningSkip.Screen.NOTICE -> if (warningPresses < 24) {
                if (stagePercent < 74f) stagePercent = 74f
                lastPressAt = now; warningPresses++
                click(0.50f * cw, 0.82f * ch)
                pulseKeys(false)
            }
            WarningSkip.Screen.MAIN_MENU, WarningSkip.Screen.MENU_DARK -> {
                if (stagePercent < 80f) stagePercent = 80f
                if (startMode == 0) {
                    stagePercent = 99f
                    onMenuScreen = false
                    autoModeDone = true
                } else if (menuPresses < 40) {
                    lastPressAt = now; menuPresses++
                    val playPos = WarningSkip.findPlayCenter(px, 320, 144) ?: (0.065f to 0.42f)
                    click(playPos.first * cw, playPos.second * ch)
                    if (menuPresses % 3 == 0) pulseKeys(true)
                }
            }
            WarningSkip.Screen.MODE_SELECT -> {
                if (stagePercent < 86f) stagePercent = 86f
                if (startMode in 2..4 && modePresses < 24) {
                    lastPressAt = now; modePresses++
                    val cx = when (startMode) { 2 -> 0.24f; 4 -> 0.76f; else -> 0.50f }
                    val cy = if (modePresses % 2 == 1) 0.72f else 0.54f
                    click(cx * cw, cy * ch)
                }
            }
            else -> {}
        }
    }

    private fun showGame() {
        if (gameShown) return
        shownAt = System.currentTimeMillis()
        gameShown = true
        Sfx.stopMusic(900L)
        val v = loading
        if (v != null) {
            v.targetPercent = 99f
            // Step cleanly 99% -> 100% ("Ready") for 1 full second -> fade into gameplay & unmute audio
            v.markCompleteAndDismiss {
                root.removeView(v)
                if (loading === v) loading = null
                nativeSetAudioMute(false)
                perf.visibility = if (GalvanConfig.bool(this, "show_perf", true)) View.VISIBLE else View.GONE
            }
        } else {
            nativeSetAudioMute(false)
            perf.visibility = if (GalvanConfig.bool(this, "show_perf", true)) View.VISIBLE else View.GONE
        }
    }

    /** Plays UE5 cutscenes cleanly on TextureView + MediaPlayer with zero end-of-video black screen. */
    private fun playCutscene(path: String) {
        if (cutsceneOverlay != null) return
        val f = java.io.File(path)
        if (!f.exists() || f.length() < 1024L) return
        val now = System.currentTimeMillis()
        if (path == lastCutscenePath && now - lastCutsceneAt < 5000L) return
        lastCutscenePath = path
        lastCutsceneAt = now

        nativeSetAudioMute(true)
        controls.releaseAll()

        val box = FrameLayout(this).apply {
            setBackgroundColor(Color.BLACK)
            isClickable = true
            isFocusable = true
        }
        val tv = TextureView(this)
        box.addView(tv, match())
        val skipHint = Ui.text(this, "Tap or press Back to skip", 13f, Color.parseColor("#AAFFFFFF")).apply {
            setPadding(Ui.dpi(context, 16f), Ui.dpi(context, 10f), Ui.dpi(context, 16f), Ui.dpi(context, 10f))
        }
        box.addView(skipHint, FrameLayout.LayoutParams(-2, -2, Gravity.BOTTOM or Gravity.END))
        box.setOnClickListener { stopCutscene() }

        tv.surfaceTextureListener = object : TextureView.SurfaceTextureListener {
            override fun onSurfaceTextureAvailable(st: SurfaceTexture, w: Int, h: Int) {
                try {
                    val mp = android.media.MediaPlayer()
                    cutscenePlayer = mp
                    mp.setDataSource(path)
                    mp.setSurface(Surface(st))
                    mp.setOnPreparedListener { it.start() }
                    mp.setOnCompletionListener { stopCutscene() }
                    mp.setOnErrorListener { _, _, _ -> stopCutscene(); true }
                    mp.prepareAsync()
                } catch (_: Throwable) {
                    stopCutscene()
                }
            }
            override fun onSurfaceTextureSizeChanged(st: SurfaceTexture, w: Int, h: Int) {}
            override fun onSurfaceTextureDestroyed(st: SurfaceTexture): Boolean = true
            override fun onSurfaceTextureUpdated(st: SurfaceTexture) {}
        }

        cutsceneOverlay = box
        root.addView(box, match())
    }

    private fun stopCutscene() {
        val mp = cutscenePlayer
        cutscenePlayer = null
        try { mp?.stop() } catch (_: Throwable) {}
        try { mp?.release() } catch (_: Throwable) {}
        val box = cutsceneOverlay
        cutsceneOverlay = null
        if (box != null) {
            box.animate().alpha(0f).setDuration(220L).withEndAction {
                try { root.removeView(box) } catch (_: Throwable) {}
                if (gameShown) nativeSetAudioMute(false)
                // Clear any post-cutscene black transition frame in UE5 cleanly
                ui.postDelayed({ pulseKeys(false) }, 140L)
            }.start()
        } else if (gameShown) {
            nativeSetAudioMute(false)
        }
    }

    // ---------------- in-game menu ----------------
    private fun openMenu() {
        try { nativeFlushPipelineCache() } catch (_: Throwable) {}
        controls.releaseAll()
        buildMenu()
        menuScrim.visibility = View.VISIBLE
        menu.visibility = View.VISIBLE
        menu.animate().cancel()
        menu.translationX = -Ui.dp(this, 420f)
        menu.animate().translationX(0f).setDuration(240).setInterpolator(android.view.animation.DecelerateInterpolator(1.8f)).start()
    }

    private fun closeMenu() {
        menu.animate().cancel()
        menuScrim.visibility = View.GONE
        menu.animate().translationX(-Ui.dp(this, 420f)).setDuration(200).withEndAction { menu.visibility = View.GONE }.start()
    }

    private fun buildMenu() {
        val c = this
        menu.removeAllViews()
        fun add(v: View) = menu.addView(v, LinearLayout.LayoutParams(-1, 0, 1f).apply { topMargin = Ui.dpi(c, 6f) })
        menu.addView(Ui.text(c, "PAUSED", 24f, Ui.LIME, Ui.bold(c)))
        add(Tile(c, "play", "Resume", primary = true, sound = "back") { closeMenu() })
        val fpsVals = intArrayOf(30, 45, 60, 0)
        val curFps = GalvanConfig.gfx(c, "g_fps")
        val fpsIdx = fpsVals.indexOf(curFps).let { if (it >= 0) it else 2 }
        add(settingRow(c, "fps", "FPS limit", Choice(c, listOf("30", "45", "60", "Max"), fpsIdx) { idx ->
            val cap = fpsVals[idx]
            GalvanConfig.put(c, "g_fps", cap); nativeSetFpsCap(cap)
        }, 230f))
        add(settingRow(c, "camera", "Camera speed", Slider(c, 30, 250, GalvanConfig.int(c, "sens_x", 100), "%") {
            GalvanConfig.put(c, "sens_x", it); GalvanConfig.put(c, "sens_y", it * 8 / 10)
        }, 230f))
        add(settingRow(c, "eye", "Button opacity", Slider(c, 20, 100, GalvanConfig.int(c, "ctrl_alpha", 75), "%") {
            GalvanConfig.put(c, "ctrl_alpha", it); controls.reload()
        }, 230f))
        add(settingRow(c, "touch", "Touch buttons", Choice(c, listOf("SHOW", "HIDE"), if (controls.hideAll) 1 else 0) {
            GalvanConfig.put(c, "hide_controls", it == 1); controls.hideAll = it == 1
        }, 180f))
        add(settingRow(c, "fps", "FPS counter", Choice(c, listOf("OFF", "ON"), if (GalvanConfig.bool(c, "show_perf", true)) 1 else 0) {
            GalvanConfig.put(c, "show_perf", it == 1); perf.visibility = if (it == 1) View.VISIBLE else View.GONE
        }, 180f))
        add(settingRow(c, "boot", "2x Frame Gen", Choice(c, listOf("OFF", "ON"), if (GalvanConfig.bool(c, "g_fg_2x", true)) 1 else 0) {
            GalvanConfig.put(c, "g_fg_2x", it == 1); nativeSetFrameGen(it == 1)
        }, 180f))
        add(Tile(c, "edit", "Edit buttons") { menuScrim.visibility = View.GONE; menu.visibility = View.GONE; openEditor() })
        add(Tile(c, "close", "Exit game", sound = "back") { confirmExitGame() })
    }

    private fun openEditor() {
        if (editor != null) return
        controls.releaseAll()
        controls.visibility = View.GONE
        val e = LayoutEditor(this) {
            editor?.let { root.removeView(it) }
            editor = null
            controls.reload(); controls.visibility = View.VISIBLE
        }
        editor = e
        root.addView(e, match())
    }

    private fun confirmExitGame() {
        if (exitConfirmOverlay != null) return
        val c = this
        val scrim = FrameLayout(c).apply {
            setBackgroundColor(Color.argb(195, 4, 10, 8))
            isClickable = true; isFocusable = true
            setOnClickListener { Sfx.play("back"); dismissExitConfirm() }
        }
        val cardBg = android.graphics.drawable.GradientDrawable().apply {
            setColor(Color.argb(245, 10, 22, 16))
            cornerRadius = Ui.dp(c, 18f)
            setStroke(Ui.dpi(c, 1.5f), Color.argb(170, 168, 242, 50))
        }
        fun mkBtn(label: String, primary: Boolean, onTap: () -> Unit): android.widget.TextView {
            val bg = android.graphics.drawable.GradientDrawable().apply {
                setColor(if (primary) Ui.LIME else Color.argb(220, 22, 44, 32))
                cornerRadius = Ui.dp(c, 12f)
                if (!primary) setStroke(Ui.dpi(c, 1f), Color.argb(120, 168, 242, 50))
            }
            return Ui.text(c, label, 14f, if (primary) Ui.INK else Ui.TEXT, Ui.bold(c)).apply {
                background = bg
                gravity = Gravity.CENTER
                setPadding(Ui.dpi(c, 20f), Ui.dpi(c, 10f), Ui.dpi(c, 20f), Ui.dpi(c, 10f))
                Ui.press(this, if (primary) "back" else "tap", onTap)
            }
        }
        val card = LinearLayout(c).apply {
            orientation = LinearLayout.VERTICAL
            background = cardBg
            setPadding(Ui.dpi(c, 24f), Ui.dpi(c, 22f), Ui.dpi(c, 24f), Ui.dpi(c, 20f))
            isClickable = true
            addView(Ui.text(c, "Exit Ben 10: Galvan?", 18f, Ui.TEXT, Ui.bold(c)))
            addView(Ui.text(c, "This will close the game and exit the app completely.", 13.5f, Ui.SUB, Ui.semi(c)).apply {
                setPadding(0, Ui.dpi(c, 8f), 0, Ui.dpi(c, 20f))
            })
            val row = LinearLayout(c).apply { orientation = LinearLayout.HORIZONTAL; gravity = Gravity.END }
            row.addView(mkBtn("Cancel", false) { dismissExitConfirm() },
                LinearLayout.LayoutParams(-2, -2).apply { rightMargin = Ui.dpi(c, 10f) })
            row.addView(mkBtn("Exit App", true) { dismissExitConfirm(); exitGame() },
                LinearLayout.LayoutParams(-2, -2))
            addView(row)
        }
        scrim.addView(card, FrameLayout.LayoutParams(Ui.dpi(c, 360f), -2, Gravity.CENTER))
        exitConfirmOverlay = scrim
        root.addView(scrim, match())
    }

    private fun dismissExitConfirm() {
        exitConfirmOverlay?.let { root.removeView(it) }
        exitConfirmOverlay = null
    }

    private fun exitGame() {
        try { nativeFlushPipelineCache() } catch (_: Throwable) {}
        rendering = false
        engineRunning = false
        GalvanBootService.stop(applicationContext)
        try { finishAffinity() } catch (_: Throwable) {}
        try { finishAndRemoveTask() } catch (_: Throwable) { finish() }
        // Exit both game and launcher cleanly to Android home
        ui.postDelayed({
            Process.killProcess(Process.myPid())
            kotlin.system.exitProcess(0)
        }, 180L)
    }

    private fun handleBack() {
        when {
            exitConfirmOverlay != null -> { Sfx.play("back"); dismissExitConfirm() }
            cutsceneOverlay != null -> { Sfx.play("back"); stopCutscene() }
            editor != null -> { Sfx.play("back"); root.removeView(editor); editor = null; controls.reload(); controls.visibility = View.VISIBLE }
            menu.visibility == View.VISIBLE -> { Sfx.play("back"); closeMenu() }
            loading != null && !gameShown -> moveTaskToBack(true)
            else -> menu()
        }
    }

    @Deprecated("Deprecated in Java")
    override fun onBackPressed() = handleBack()

    override fun onWindowFocusChanged(hasFocus: Boolean) {
        super.onWindowFocusChanged(hasFocus)
        if (hasFocus) immersive() else if (::controls.isInitialized) controls.releaseAll()
    }

    override fun onResume() {
        super.onResume()
        if (!gameShown) Sfx.startMusic(this)
    }

    override fun onPause() {
        try { nativeFlushPipelineCache() } catch (_: Throwable) {}
        if (::controls.isInitialized) controls.releaseAll()
        Sfx.pauseMusic()
        super.onPause()
    }

    private fun immersive() {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
            window.setDecorFitsSystemWindows(false)
            window.insetsController?.let {
                it.hide(WindowInsets.Type.statusBars() or WindowInsets.Type.navigationBars())
                it.systemBarsBehavior = WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE
            }
        } else {
            @Suppress("DEPRECATION")
            window.decorView.systemUiVisibility = (View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY or View.SYSTEM_UI_FLAG_FULLSCREEN or
                View.SYSTEM_UI_FLAG_HIDE_NAVIGATION or View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN or
                View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION or View.SYSTEM_UI_FLAG_LAYOUT_STABLE)
        }
    }

    // ---------------- engine ----------------
    override fun onSurfaceTextureAvailable(st: SurfaceTexture, width: Int, height: Int) {
        val kept = keptTexture
        if (kept != null) {
            if (kept !== st) screen.setSurfaceTexture(kept)
        } else if (!EngineState.booted) {
            st.setDefaultBufferSize(renderW, renderH)
            val surface = Surface(st)
            keptTexture = st
            keptSurface = surface
            nativeOnSurfaceReady(surface, renderW, renderH, exePath)
            EngineState.booted = true
            engineRunning = true
            // Zero status-bar notifications during loading or gameplay (v11.5.2)
            val app = applicationContext
            sharedExecThread = Thread {
                execTid = Process.myTid()
                while (engineRunning) {
                    val status = nativeStepExecution(250000)
                    if (!status.contains("Running")) {
                        EngineState.booted = false
                        engineRunning = false
                        runOnUiThread { Ui.toast(app, "The game stopped. A log was saved in the galvan folder.", true); exitGame() }
                        break
                    }
                }
                GalvanBootService.stop(app)
            }.apply { priority = Thread.MAX_PRIORITY; start() }
        }
        startWatching()
    }

    override fun onSurfaceTextureSizeChanged(st: SurfaceTexture, width: Int, height: Int) = st.setDefaultBufferSize(renderW, renderH)

    /** false = we keep the texture, so the engine's surface stays valid in the background. */
    override fun onSurfaceTextureDestroyed(st: SurfaceTexture): Boolean = st !== keptTexture

    override fun onSurfaceTextureUpdated(st: SurfaceTexture) {}

    private fun reattach() {
        val kept = keptTexture ?: return
        if (screen.surfaceTexture !== kept) try { screen.setSurfaceTexture(kept) } catch (_: Exception) {}
    }

    private fun startWatching() {
        if (renderThread?.isAlive == true && rendering) return
        rendering = true
        renderThread = Thread { watch() }.apply { start() }
    }

    private fun stopWatching() {
        rendering = false
        try { renderThread?.join(300) } catch (_: Exception) {}
        renderThread = null
    }

    override fun onStart() {
        super.onStart()
        if (::screen.isInitialized && keptTexture != null) { reattach(); startWatching() }
    }

    /* the watchdog must not count time in the background, where the engine is waiting, as a hang */
    override fun onStop() {
        stopWatching()
        super.onStop()
    }

    /** Draws the placeholder until the game takes over, and reads progress twice a second. */
    private fun watch() {
        var phase = 0f
        var lastPoll = System.currentTimeMillis()
        var lastIat = -1L
        var lastIatChange = lastPoll
        var lastFrames = -1L
        var lastOutFrames = -1L
        var smoothFps = 0f
        var smoothOutFps = 0f
        var goodPolls = 0
        var firstFrameAt = 0L
        var notifiedAt = 0L
        while (rendering) {
            nativeRenderFrame(phase)
            phase += 0.05f
            val now = System.currentTimeMillis()
            val pollMs = if (!gameShown) 180L else 500L
            if (now - lastPoll < pollMs) { try { Thread.sleep(16) } catch (_: Exception) {}; continue }
            val dt = now - lastPoll
            lastPoll = now
            val status = nativePollStatus()
            val iat = nativePollIatCount()
            if (iat != lastIat) { lastIat = iat; lastIatChange = now }
            else if (iat > 0L && now - lastIatChange >= 45000L) {
                nativeDumpHang("UI_WATCHDOG_45S")
                runOnUiThread { Ui.toast(this, "The game stopped responding. A log was saved.", true); exitGame() }
                break
            }
            val frames = Regex("""UE5 Frames:\s*(\d+)""").find(status)?.groupValues?.get(1)?.toLongOrNull() ?: 0L
            val percent = Regex("""Boot:\s*(\d+)%""").find(status)?.groupValues?.get(1)?.toIntOrNull() ?: 0
            val outFrames = nativeGetOutputPresentCount()
            val instFps = if (lastFrames >= 0 && dt > 0L) ((frames - lastFrames) * 1000f / dt) else 0f
            smoothFps = if (smoothFps <= 0f) instFps else (smoothFps * 0.65f + instFps * 0.35f)
            val rawFps = smoothFps.roundToInt()
            val instOutFps = if (lastOutFrames >= 0 && dt > 0L) ((outFrames - lastOutFrames) * 1000f / dt) else instFps
            smoothOutFps = if (smoothOutFps <= 0f) instOutFps else (smoothOutFps * 0.60f + instOutFps * 0.40f)
            val displayFps = max(rawFps, smoothOutFps.roundToInt())
            lastFrames = frames
            lastOutFrames = outFrames
            if (frames > 0 && firstFrameAt == 0L) firstFrameAt = now
            val target = GalvanConfig.int(this, "ready_fps", 30)
            goodPolls = if (frames > 0 && rawFps >= target - 2) goodPolls + 1 else 0
            val padSeen = nativePadPolls() > 20
            val pendingCutscene = if (frames > 0 && cutsceneOverlay == null) nativePollCutscene() else null
            boost()
            // Keep loading overlay up until world/character fully settles (45s safety fallback)
            val good = (autoModeDone && pictureSeen && !warningUp && !onMenuScreen) || (firstFrameAt > 0 && now - firstFrameAt > 45000 && !warningUp)
            val canSkip = firstFrameAt > 0 && now - firstFrameAt > 25000
            val bootScaled = (percent * 0.70f).coerceIn(1f, 70f)
            val displayPct = if (good) 99f else max(bootScaled, stagePercent).coerceIn(1f, 98f)
            runOnUiThread {
                if (padSeen != autoPad) {
                    autoPad = padSeen
                    controls.autoPad = padSeen
                    nativeSetInputMode(effectiveMode())
                }
                if (frames > 0) lookForWarning()
                if (!pendingCutscene.isNullOrEmpty() && gameShown) playCutscene(pendingCutscene)
                loading?.let {
                    it.targetPercent = displayPct; it.canSkip = canSkip
                }
                if (good && !gameShown) showGame()
                perf.fps = displayFps
            }
        }
    }

    /** Asks Android (12+) to keep the engine thread on fast clocks. */
    private fun boost() {
        if (Build.VERSION.SDK_INT < 31 || execTid == 0) return
        try {
            if (hint == null) hint = getSystemService(PerformanceHintManager::class.java)?.createHintSession(intArrayOf(execTid), 8_000_000L)
            hint?.reportActualWorkDuration(16_000_000L)
        } catch (_: Throwable) {}
    }

    override fun onDestroy() {
        stopWatching()
        try { hint?.close() } catch (_: Throwable) {}
        super.onDestroy()
    }
}
