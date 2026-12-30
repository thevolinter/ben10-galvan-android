package com.volvision.galvan.recomp

import android.Manifest
import android.app.Activity
import android.content.Intent
import android.content.pm.PackageManager
import android.graphics.Color
import android.net.Uri
import android.os.Build
import android.os.Bundle
import android.os.Environment
import android.provider.Settings
import android.view.Gravity
import android.view.KeyEvent
import android.view.View
import android.view.WindowInsets
import android.view.WindowInsetsController
import android.view.WindowManager
import android.widget.FrameLayout
import android.widget.LinearLayout
import android.widget.Toast
import java.io.File

class MainActivity : Activity() {
    private lateinit var root: FrameLayout
    private lateinit var home: FrameLayout
    private lateinit var nav: Nav
    private var overlay: View? = null
    private var gate: View? = null
    private var setup: View? = null
    private var setupStep = 0
    private var opening: View? = null
    private var launching = false
    private var updateNote = ""

    private fun dp(v: Float) = Ui.dpi(this, v)

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        Sfx.init(this)
        window.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
        window.attributes = window.attributes.apply {
            layoutInDisplayCutoutMode = WindowManager.LayoutParams.LAYOUT_IN_DISPLAY_CUTOUT_MODE_SHORT_EDGES
        }
        root = FrameLayout(this).apply { setBackgroundColor(Color.BLACK) }
        root.addView(ArtView(this, 0, "hero"), match())
        home = FrameLayout(this)
        root.addView(home, match())
        val pages = FrameLayout(this)
        root.addView(pages, match())
        nav = Nav(this, pages)
        nav.onRootShown = { buildHome(); home.visibility = View.VISIBLE }
        nav.onRootCovered = { if (nav.depth > 0) home.visibility = View.INVISIBLE }
        nav.onBackIntercept = { dismissFrontModal() }
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU) {
            onBackInvokedDispatcher.registerOnBackInvokedCallback(android.window.OnBackInvokedDispatcher.PRIORITY_DEFAULT) {
                handleBack()
            }
        }
        setContentView(root)
        immersive()
        buildHome()
        if (!GalvanConfig.bool(this, "setup_done", false) || !hasStorage()) showSetup()
        if (savedInstanceState == null && !EngineState.booted) showOpening()
    }

    private fun match() = FrameLayout.LayoutParams(-1, -1)

    /** Plain opening screen shown on a fresh start. */
    private fun showOpening() {
        val t = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL; gravity = Gravity.CENTER; setBackgroundColor(Color.BLACK); isClickable = true; elevation = dp(20f).toFloat()
        }
        t.addView(android.widget.ImageView(this).apply { setImageBitmap(Ui.mark(context)) }, LinearLayout.LayoutParams(dp(150f), dp(150f)))
        t.addView(Ui.text(this, "Ben 10: Galvan — Open-Source Android ARM64 Port", 19f, Ui.TEXT, Ui.semi(this)).apply { gravity = Gravity.CENTER },
            LinearLayout.LayoutParams(-1, -2).apply { topMargin = dp(22f) })
        t.addView(Ui.text(this, "TEST VERSION ONLY · ALPHA RELEASE", 14f, Ui.LIME, Ui.bold(this)).apply {
            gravity = Gravity.CENTER; letterSpacing = 0.14f
        }, LinearLayout.LayoutParams(-1, -2).apply { topMargin = dp(12f) })
        opening = t
        root.addView(t, match())
        Sfx.play("intro")
        t.animate().alpha(0f).setStartDelay(2000).setDuration(400).withEndAction { root.removeView(t); opening = null }.start()
    }

    override fun onResume() {
        super.onResume()
        launching = false
        root.animate().alpha(1f).setDuration(150).start()
        immersive()
        Sfx.startMusic(this)
        if (nav.depth == 0) buildHome() else nav.refresh()
        setup?.let { showSetup() }
        UpdateChannel.pending(this)?.let { showGate(it) }
        checkUpdate(false)
    }

    override fun onPause() {
        if (!launching) Sfx.pauseMusic()
        super.onPause()
    }

    override fun onWindowFocusChanged(hasFocus: Boolean) {
        super.onWindowFocusChanged(hasFocus)
        if (hasFocus) immersive()
    }

    override fun onKeyDown(keyCode: Int, event: KeyEvent?): Boolean {
        when (keyCode) {
            KeyEvent.KEYCODE_BUTTON_B, KeyEvent.KEYCODE_ESCAPE -> {
                handleBack()
                return true
            }
            KeyEvent.KEYCODE_BUTTON_A, KeyEvent.KEYCODE_DPAD_CENTER -> {
                val f = currentFocus
                if (f != null && f.isClickable) {
                    f.performClick()
                    return true
                }
            }
        }
        return super.onKeyDown(keyCode, event)
    }

    /** Closes the front-most open modal without touching any page behind it. Returns true if a modal was closed. */
    private fun dismissFrontModal(): Boolean {
        if (opening != null) return true
        if (driverModal != null) {
            Sfx.play("back")
            driverModalDismissed = true
            hideDriverProgress()
            return true
        }
        if (overlay != null) {
            Sfx.play("back")
            closeEditor()
            return true
        }
        return false
    }

    private fun handleBack() {
        if (dismissFrontModal()) return
        when {
            gate != null -> moveTaskToBack(true)
            setup != null -> {
                if (setupStep > 0) {
                    Sfx.play("back")
                    setupStep--
                    showSetup()
                } else if (GalvanConfig.bool(this, "setup_done", false) && hasStorage()) {
                    Sfx.play("back")
                    setup?.let { root.removeView(it) }
                    setup = null
                    buildHome()
                } else {
                    moveTaskToBack(true)
                }
            }
            nav.depth > 0 -> { Sfx.play("back"); nav.pop() }
            else -> moveTaskToBack(true)
        }
    }

    @Deprecated("Deprecated in Java")
    override fun onBackPressed() = handleBack()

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
                View.SYSTEM_UI_FLAG_HIDE_NAVIGATION or View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN or View.SYSTEM_UI_FLAG_LAYOUT_STABLE)
        }
    }

    // ---------------- update gate ----------------
    private fun checkUpdate(manual: Boolean) {
        if (manual) { updateNote = "Checking..."; nav.refresh() }
        UpdateChannel.check(this, force = manual) { state, info ->
            updateNote = when (state) {
                UpdateChannel.State.CURRENT -> "You have the latest version"
                UpdateChannel.State.REQUIRED -> "Update required"
                else -> "Could not reach the update server"
            }
            if (info != null) showGate(info) else { gate?.let { root.removeView(it) }; gate = null }
            if (manual) nav.refresh()
        }
    }

    /** Covers the whole launcher. The only way past it is installing the new version. */
    private fun showGate(info: UpdateChannel.Info) {
        if (gate != null) return
        closeEditor()
        val box = FrameLayout(this).apply { isClickable = true }
        box.addView(ArtView(this, Color.parseColor("#E607130B"), "omni"), match())
        val col = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL; gravity = Gravity.CENTER_HORIZONTAL }
        col.addView(Ui.text(this, "Update required", 36f, Ui.TEXT, Ui.bold(this)))
        col.addView(Ui.text(this, "Version ${info.latest} is out. You have ${UpdateChannel.currentVersion(this)}.", 16f, Ui.SUB).apply { setPadding(0, dp(8f), 0, dp(14f)) })
        col.addView(Ui.text(this, info.notes, 17f).apply { gravity = Gravity.CENTER; maxLines = 6; ellipsize = android.text.TextUtils.TruncateAt.END })
        col.addView(Tile(this, "download", "Update now", "Opens the configured release download page", primary = true, sound = "select") { open(info.url) },
            LinearLayout.LayoutParams(dp(360f), dp(66f)).apply { topMargin = dp(20f) })
        box.addView(col, FrameLayout.LayoutParams(dp(560f), -2, Gravity.CENTER))
        gate = box
        box.alpha = 0f
        root.addView(box, match())
        opening?.bringToFront()
        box.animate().alpha(1f).setDuration(250).start()
    }

    private fun open(url: String) {
        try { startActivity(Intent(Intent.ACTION_VIEW, Uri.parse(url))) }
        catch (_: Exception) { Ui.toast(this, "No app can open the link", false) }
    }

    // ---------------- first-run setup ----------------
    private fun unrestricted() = (getSystemService(POWER_SERVICE) as android.os.PowerManager).isIgnoringBatteryOptimizations(packageName)

    private fun hasNetwork(): Boolean {
        return try {
            val cm = getSystemService(CONNECTIVITY_SERVICE) as android.net.ConnectivityManager
            val net = cm.activeNetwork ?: return false
            val caps = cm.getNetworkCapabilities(net) ?: return false
            caps.hasCapability(android.net.NetworkCapabilities.NET_CAPABILITY_INTERNET)
        } catch (_: Throwable) { false }
    }

    private fun askNetwork() {
        try {
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.Q) {
                startActivity(Intent(Settings.Panel.ACTION_INTERNET_CONNECTIVITY))
            } else {
                startActivity(Intent(Settings.ACTION_WIRELESS_SETTINGS))
            }
        } catch (_: Exception) {
            try { startActivity(Intent(Settings.ACTION_WIRELESS_SETTINGS)) } catch (_: Exception) { appSettings() }
        }
    }

    @android.annotation.SuppressLint("BatteryLife")
    private fun askUnrestricted() {
        try { startActivity(Intent(Settings.ACTION_REQUEST_IGNORE_BATTERY_OPTIMIZATIONS, Uri.parse("package:$packageName"))) }
        catch (_: Exception) { appSettings() }
    }

    private fun appSettings() {
        try { startActivity(Intent(Settings.ACTION_APPLICATION_DETAILS_SETTINGS, Uri.parse("package:$packageName"))) } catch (_: Exception) {}
    }

    /** Xiaomi, Redmi and Poco phones have their own autostart switch that Android cannot ask for. */
    private fun autostart() {
        try { startActivity(Intent().setClassName("com.miui.securitycenter", "com.miui.permcenter.autostart.AutoStartManagementActivity")) }
        catch (_: Exception) { appSettings() }
    }

    private fun showSetup() {
        setup?.let { root.removeView(it) }
        val step = setupStep.coerceIn(0, 2)
        setupStep = step
        val artName = when (step) { 0 -> "wildmutt"; 1 -> "shock"; else -> "cannonbolt" }
        val box = FrameLayout(this).apply { isClickable = true }
        box.addView(ArtView(this, Color.parseColor("#E607130B"), artName), match())
        val col = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL; setPadding(dp(36f), dp(14f), dp(36f), dp(14f)) }

        val header = LinearLayout(this).apply { orientation = LinearLayout.HORIZONTAL; gravity = Gravity.CENTER_VERTICAL }
        val titleText = when (step) {
            0 -> "Setup · Permissions"
            1 -> "Setup · GPU Driver"
            else -> "Setup · Performance & Options"
        }
        val subText = when (step) {
            0 -> "Allow required permissions once to run the game."
            1 -> "Choose System GPU, import a custom .zip/.so driver, or download Turnip."
            else -> "Tune FPS, 2x Frame Gen, audio, and fast boot before playing."
        }
        header.addView(Ui.text(this, titleText, 26f, Ui.TEXT, Ui.bold(this)), LinearLayout.LayoutParams(0, -2, 1f))
        header.addView(Ui.text(this, "STEP ${step + 1} / 3", 13f, Ui.LIME, Ui.bold(this)))
        col.addView(header, LinearLayout.LayoutParams(-1, -2))
        col.addView(Ui.text(this, subText, 13.5f, Ui.SUB).apply { setPadding(0, dp(2f), 0, dp(6f)) })

        when (step) {
            0 -> {
                fun permRow(title: String, note: String, done: Boolean, action: () -> Unit) {
                    val t = Tile(this, if (done) "check" else "next", title, if (done) "Ready" else note) { action() }
                    t.selectedMark = done
                    col.addView(t, LinearLayout.LayoutParams(-1, 0, 1f).apply { topMargin = dp(6f) })
                }
                permRow("Game files", "Required · Access game folder", hasStorage()) { askStorage() }
                permRow("No battery restriction", "Required · Smooth game performance", unrestricted()) { askUnrestricted() }
                permRow("Network & Internet", "Required · GPU drivers & updates", hasNetwork()) { askNetwork() }
                permRow("Autostart (Xiaomi, Poco, Redmi)", "Optional", false) { autostart() }
                val allRequired = hasStorage() && unrestricted() && hasNetwork()
                val nextBtn = Tile(this, "next",
                    if (allRequired) "Next: GPU Driver" else "Complete required permissions to continue",
                    primary = allRequired, sound = "select") {
                    if (allRequired) {
                        setupStep = 1
                        showSetup()
                    } else {
                        Ui.toast(this, "Please enable all required permissions above", false)
                    }
                }
                col.addView(nextBtn, LinearLayout.LayoutParams(-1, dp(56f)).apply { topMargin = dp(10f) })
            }
            1 -> {
                if (!GpuDriverManager.liveLoaded) {
                    GpuDriverManager.fetchOnlineLibrary {
                        runOnUiThread { if (setup != null && setupStep == 1) showSetup() }
                    }
                }
                val curId = GpuDriverManager.activeId(this)
                val activeName = GpuDriverManager.activeName(this)
                val activeSrc = GpuDriverManager.activeSourceLabel(this)
                val list = GpuDriverManager.liveLibrary

                col.scrollItems { inner ->
                    val activeBanner = Tile(this, "check", "Selected: $activeName", "$activeSrc · Ready for launch", sound = "select") {}
                    activeBanner.selectedMark = true
                    inner.row(activeBanner)

                    val sysTile = Tile(this, "preset", "System Default (Stock GPU)",
                        if (curId == "system") "Currently selected · Built-in phone Vulkan driver" else "Tap to use built-in phone Vulkan driver", sound = "select") {
                        GpuDriverManager.selectSystemDefault(this)
                        Ui.toast(this, "Selected: System Default (Stock GPU)", false)
                        showSetup()
                    }
                    sysTile.selectedMark = (curId == "system")
                    inner.row(sysTile)

                    inner.row(Tile(this, "folder", "Import Custom GPU Driver (.zip / .so)",
                        if (driverBusyText.isNotEmpty()) driverBusyText else if (curId.startsWith("custom_")) "Currently selected: $activeName" else "Pick a Turnip or Adreno driver from storage", sound = "select") {
                        try {
                            startActivityForResult(
                                Intent(Intent.ACTION_OPEN_DOCUMENT).addCategory(Intent.CATEGORY_OPENABLE).setType("*/*"),
                                11
                            )
                        } catch (_: Exception) {
                            Ui.toast(this, "No file picker found", false)
                        }
                    })

                    inner.row(Tile(this, "reset", "Refresh Online Drivers (${list.size})",
                        "Fetch latest Turnip & Qualcomm releases") {
                        showDriverProgress("Updating Driver Library", "Fetching latest Turnip & Qualcomm releases...", 30, startNew = true)
                        GpuDriverManager.fetchOnlineLibrary { fetched ->
                            runOnUiThread {
                                hideDriverProgress()
                                Ui.toast(this, "Loaded ${fetched.size} drivers", false)
                                if (setup != null && setupStep == 1) showSetup()
                            }
                        }
                    })

                    for (entry in list) {
                        val installed = GpuDriverManager.installedSoFor(this, entry.id) != null
                        val sub = when {
                            curId == entry.id -> "Active · ${entry.note}"
                            installed -> "Downloaded · Tap to apply"
                            else -> "Tap to download & apply · ${entry.note}"
                        }
                        val t = Tile(this, if (installed) "check" else "update", entry.name, sub, sound = "select") {
                            showDriverProgress(
                                if (installed) "Setting Up Driver" else "Downloading GPU Driver",
                                if (installed) "Applying ${entry.name}..." else "Connecting for ${entry.name}...",
                                if (installed) 60 else 5,
                                startNew = true
                            )
                            GpuDriverManager.downloadAndApply(
                                this, entry,
                                onProgress = { pct, msg ->
                                    runOnUiThread {
                                        driverBusyText = msg
                                        showDriverProgress(
                                            if (pct >= 80) "Setting Up Driver" else "Downloading GPU Driver",
                                            msg, pct
                                        )
                                    }
                                },
                                onComplete = { _, msg ->
                                    runOnUiThread {
                                        driverBusyText = ""
                                        hideDriverProgress()
                                        Ui.toast(this, msg, true)
                                        if (setup != null && setupStep == 1) showSetup()
                                        if (nav.depth > 0) nav.refresh()
                                    }
                                }
                            )
                        }
                        t.selectedMark = (curId == entry.id)
                        inner.row(t)
                    }
                }

                val navRow = LinearLayout(this).apply { orientation = LinearLayout.HORIZONTAL }
                navRow.addView(Tile(this, "back", "Back", sound = "back") { setupStep = 0; showSetup() },
                    LinearLayout.LayoutParams(0, dp(54f), 0.7f))
                navRow.addView(Tile(this, "next", "Next: Options", primary = true, sound = "select") { setupStep = 2; showSetup() },
                    LinearLayout.LayoutParams(0, dp(54f), 1.3f).apply { marginStart = dp(10f) })
                col.addView(navRow, LinearLayout.LayoutParams(-1, -2).apply { topMargin = dp(10f) })
            }
            else -> {
                col.scrollItems { inner ->
                    val fpsVals = intArrayOf(30, 45, 60, 0)
                    val curFps = GalvanConfig.gfx(this, "g_fps")
                    val fpsIdx = fpsVals.indexOf(curFps).let { if (it >= 0) it else 2 }
                    inner.row(settingRow(this, "fps", "FPS limit", Choice(this, listOf("30 FPS", "45 FPS", "60 FPS", "Max"), fpsIdx) { idx ->
                        GalvanConfig.put(this, "g_fps", fpsVals[idx])
                    }, 380f))
                    inner.row(settingRow(this, "boot", "2x Frame Gen", Choice(this, listOf("OFF", "ON"), if (GalvanConfig.bool(this, "g_fg_2x", true)) 1 else 0) {
                        GalvanConfig.put(this, "g_fg_2x", it == 1)
                    }, 180f))
                    inner.row(settingRow(this, "fps", "FPS counter in game", Choice(this, listOf("OFF", "ON"), if (GalvanConfig.bool(this, "show_perf", true)) 1 else 0) {
                        GalvanConfig.put(this, "show_perf", it == 1)
                    }, 180f))
                    inner.row(settingRow(this, "sound", "Game audio (XAudio2)", Choice(this, listOf("OFF", "ON"), if (GalvanConfig.bool(this, "game_audio", true)) 1 else 0) {
                        GalvanConfig.put(this, "game_audio", it == 1)
                    }, 180f))
                    inner.row(settingRow(this, "boot", "Faster start (Fast Boot)", Choice(this, listOf("OFF", "ON"), if (GalvanConfig.bool(this, "fast_boot", true)) 1 else 0) {
                        GalvanConfig.put(this, "fast_boot", it == 1)
                    }, 180f))
                    inner.row(settingRow(this, "play", "Skip Early Access & Notice", Choice(this, listOf("OFF", "ON"), if (GalvanConfig.bool(this, "auto_skip_intro", true)) 1 else 0) {
                        GalvanConfig.put(this, "auto_skip_intro", it == 1)
                    }, 180f))
                    inner.row(settingRow(this, "fps", "High refresh screen", Choice(this, listOf("OFF", "ON"), if (GalvanConfig.bool(this, "high_hz", true)) 1 else 0) {
                        GalvanConfig.put(this, "high_hz", it == 1)
                    }, 180f))
                }

                val navRow = LinearLayout(this).apply { orientation = LinearLayout.HORIZONTAL }
                navRow.addView(Tile(this, "back", "Back", sound = "back") { setupStep = 1; showSetup() },
                    LinearLayout.LayoutParams(0, dp(54f), 0.7f))
                navRow.addView(Tile(this, "play", "Finish", primary = true, sound = "select") {
                    GalvanConfig.put(this, "setup_done", true)
                    setupStep = 0
                    setup?.let { v -> root.removeView(v) }
                    setup = null
                    buildHome()
                }, LinearLayout.LayoutParams(0, dp(54f), 1.3f).apply { marginStart = dp(10f) })
                col.addView(navRow, LinearLayout.LayoutParams(-1, -2).apply { topMargin = dp(10f) })
            }
        }

        box.addView(col, match())
        setup = box
        root.addView(box, match())
        driverModal?.bringToFront()
        gate?.bringToFront()
        opening?.bringToFront()
    }

    // ---------------- home ----------------
    private fun launchMode(mode: Int) {
        if (!hasStorage()) { askStorage(); return }
        if (!File(GalvanConfig.exePath(this)).exists() && !EngineState.booted) { nav.push(filesPage(), true); return }
        GalvanConfig.put(this, "start_mode", mode)
        launchGame()
    }

    private fun buildHome() {
        home.removeAllViews()
        val found = File(GalvanConfig.exePath(this)).exists()
        val running = EngineState.booted

        // Soft top and bottom gradient scrims so the full-screen art stays crisp behind the controls
        fun shade(from: Int, to: Int) = View(this).apply {
            background = android.graphics.drawable.GradientDrawable(android.graphics.drawable.GradientDrawable.Orientation.TOP_BOTTOM, intArrayOf(from, to))
        }
        val dark = Color.parseColor("#F004100A")
        home.addView(shade(dark, Color.TRANSPARENT), FrameLayout.LayoutParams(-1, dp(105f), Gravity.TOP))
        home.addView(shade(Color.TRANSPARENT, dark), FrameLayout.LayoutParams(-1, dp(230f), Gravity.BOTTOM))

        val title = LinearLayout(this).apply { gravity = Gravity.CENTER_VERTICAL }
        Ui.mark(this)?.let { bmp ->
            val markImg = android.widget.ImageView(this).apply {
                setImageBitmap(bmp)
                scaleType = android.widget.ImageView.ScaleType.FIT_CENTER
                alpha = 0.88f
            }
            title.addView(markImg, LinearLayout.LayoutParams(dp(34f), dp(34f)).apply { marginEnd = dp(10f) })
        }
        title.addView(Ui.text(this, "BEN 10 ", 34f, Ui.TEXT, Ui.bold(this)))
        title.addView(Ui.text(this, "GALVAN", 34f, Ui.LIME, Ui.bold(this)))
        home.addView(title, FrameLayout.LayoutParams(-2, -2, Gravity.TOP or Gravity.START).apply { marginStart = dp(30f); topMargin = dp(18f) })

        val bottomStack = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL }

        // Direct 3-mode selector right on the Launcher Home Screen (skips Continue, Notice & Play menus)
        if (!running && hasStorage() && found) {
            val modeRow = LinearLayout(this).apply { orientation = LinearLayout.HORIZONTAL }
            val adventure = Tile(this, "play", "ADVENTURE", "Direct launch", primary = false, sound = "play") { launchMode(2) }
            val sandbox = Tile(this, "play", "SANDBOX", "Direct launch", primary = true, sound = "play") { launchMode(3) }
            val training = Tile(this, "play", "TRAINING", "Direct launch", primary = false, sound = "play") { launchMode(4) }
            modeRow.addView(adventure, LinearLayout.LayoutParams(0, dp(66f), 1f))
            modeRow.addView(sandbox, LinearLayout.LayoutParams(0, dp(66f), 1.15f).apply { marginStart = dp(10f) })
            modeRow.addView(training, LinearLayout.LayoutParams(0, dp(66f), 1f).apply { marginStart = dp(10f) })
            bottomStack.addView(modeRow, LinearLayout.LayoutParams(-1, -2).apply { bottomMargin = dp(10f) })
            sandbox.post { sandbox.requestFocus() }
        }

        val dock = LinearLayout(this).apply { gravity = Gravity.BOTTOM }
        if (running || !hasStorage() || !found) {
            val play = Tile(this, "play", if (running) "RESUME" else if (!hasStorage()) "ALLOW" else "GAME FILES",
                if (running) "Back to running game" else if (!hasStorage()) "File access needed" else "Game not found",
                primary = true, sound = "play") {
                if (!hasStorage()) askStorage() else if (!File(GalvanConfig.exePath(this)).exists() && !EngineState.booted) nav.push(filesPage(), true) else launchGame()
            }
            dock.addView(play, LinearLayout.LayoutParams(0, dp(72f), 2.2f))
            play.post { play.requestFocus() }
        }
        fun item(icon: String, name: String, left: Boolean, first: Boolean = false, page: () -> Nav.Page) =
            dock.addView(DockItem(this, icon, name) { nav.push(page(), left) },
                LinearLayout.LayoutParams(0, dp(72f), 1f).apply { if (!first) marginStart = dp(8f) })
        val noLeadTile = !running && hasStorage() && found
        item("gfx", "Graphics", true, first = noLeadTile) { graphicsPage() }
        item("pad", "Controls", true) { controlsPage() }
        item("sound", "Sound", true) { soundPage() }
        item("folder", "Files", false) { filesPage() }
        item("update", "Updates", false) { updatePage() }
        item("info", "About", false) { aboutPage() }
        bottomStack.addView(dock, LinearLayout.LayoutParams(-1, -2))

        home.addView(bottomStack, FrameLayout.LayoutParams(-1, -2, Gravity.BOTTOM).apply {
            marginStart = dp(30f); marginEnd = dp(30f); bottomMargin = dp(18f)
        })
    }

    private fun screenSize(): Pair<Int, Int> {
        val dm = android.util.DisplayMetrics()
        @Suppress("DEPRECATION") windowManager.defaultDisplay.getRealMetrics(dm)
        return maxOf(dm.widthPixels, dm.heightPixels) to minOf(dm.widthPixels, dm.heightPixels)
    }

    // ---------------- page helpers ----------------
    private fun LinearLayout.line(v: View) = addView(v, LinearLayout.LayoutParams(-1, 0, 1f).apply { topMargin = dp(8f) })
    private fun LinearLayout.pad(n: Int) { repeat(n) { line(View(context)) } }

    /** Tiles that open sub pages. */
    private fun LinearLayout.go(icon: String, title: String, value: String, page: () -> Nav.Page) =
        line(Tile(context, icon, title, value) { nav.push(page()) })

    private fun LinearLayout.pick(icon: String, title: String, labels: List<String>, values: List<Int>, key: String, def: Int) =
        line(settingRow(context, icon, title, Choice(context, labels, values.indexOf(GalvanConfig.int(context, key, def))) { GalvanConfig.put(context, key, values[it]) }, 420f))

    private fun LinearLayout.gfx(icon: String, title: String, labels: List<String>, values: List<Int>, key: String) =
        line(settingRow(context, icon, title, Choice(context, labels, values.indexOf(GalvanConfig.gfx(context, key))) { GalvanConfig.put(context, key, values[it]) }, 420f))

    private fun LinearLayout.flag(icon: String, title: String, key: String, def: Boolean, after: () -> Unit = {}) =
        line(settingRow(context, icon, title, Choice(context, listOf("OFF", "ON"), if (GalvanConfig.bool(context, key, def)) 1 else 0) {
            GalvanConfig.put(context, key, it == 1); after()
        }, 180f))

    private fun LinearLayout.slide(icon: String, title: String, key: String, def: Int, min: Int, max: Int, unit: String, after: () -> Unit = {}) =
        line(settingRow(context, icon, title, Slider(context, min, max, GalvanConfig.int(context, key, def), unit) { GalvanConfig.put(context, key, it); after() }, 420f))

    /** A page where exactly one of a few options is active. */
    private fun options(title: String, icon: String, items: List<Pair<String, String>>, current: () -> Int, set: (Int) -> Unit) = Nav.Page(title) { b ->
        items.forEachIndexed { i, (name, note) ->
            val t = Tile(b.context, icon, name, note, sound = "select") { set(i); nav.refresh() }
            t.selectedMark = current() == i
            b.line(t)
        }
        b.pad((5 - items.size).coerceAtLeast(0))
    }

    // ---------------- graphics ----------------
    private fun presetName() = GalvanConfig.currentGfxPreset(this).let { if (it < 0) "Custom" else GalvanConfig.gfxPresets.keys.elementAt(it) }
    private val caps = listOf(30, 45, 60, 90, 0)
    private fun capName() = GalvanConfig.gfx(this, "g_fps").let { if (it == 0) "Max" else "$it" }

    private var driverBusyText = ""
    private var driverModal: View? = null
    private var driverModalDismissed = false
    private var driverModalTitle: android.widget.TextView? = null
    private var driverModalSub: android.widget.TextView? = null
    private var driverModalBar: android.widget.ProgressBar? = null
    private var driverModalPct: android.widget.TextView? = null

    private fun showDriverProgress(title: String, status: String, pct: Int, startNew: Boolean = false) {
        if (startNew) driverModalDismissed = false
        if (driverModalDismissed && driverModal == null) return
        if (driverModal == null) {
            val scrim = FrameLayout(this).apply {
                setBackgroundColor(Color.parseColor("#CC050D08"))
                isClickable = true
                isFocusable = true
                setOnClickListener {
                    Sfx.play("back")
                    driverModalDismissed = true
                    hideDriverProgress()
                }
            }
            val card = LinearLayout(this).apply {
                orientation = LinearLayout.VERTICAL
                isClickable = true
                setPadding(dp(28f), dp(22f), dp(28f), dp(22f))
                background = android.graphics.drawable.GradientDrawable().apply {
                    setColor(Color.parseColor("#F20A1A10"))
                    setStroke(dp(1.5f), Ui.LIME)
                    cornerRadius = dp(16f).toFloat()
                }
            }
            val headerRow = LinearLayout(this).apply { gravity = Gravity.CENTER_VERTICAL }
            val spin = android.widget.ProgressBar(this).apply {
                isIndeterminate = true
                indeterminateTintList = android.content.res.ColorStateList.valueOf(Ui.LIME)
            }
            headerRow.addView(spin, LinearLayout.LayoutParams(dp(26f), dp(26f)))
            val tView = Ui.text(this, title, 20f, Ui.TEXT, Ui.bold(this)).apply { setPadding(dp(12f), 0, 0, 0) }
            headerRow.addView(tView, LinearLayout.LayoutParams(0, -2, 1f))
            val pView = Ui.text(this, "$pct%", 18f, Ui.LIME, Ui.bold(this))
            headerRow.addView(pView, LinearLayout.LayoutParams(-2, -2))
            card.addView(headerRow, LinearLayout.LayoutParams(-1, -2))

            val sView = Ui.text(this, status, 14f, Ui.SUB).apply { setPadding(0, dp(10f), 0, dp(12f)) }
            card.addView(sView, LinearLayout.LayoutParams(-1, -2))

            val bar = android.widget.ProgressBar(this, null, android.R.attr.progressBarStyleHorizontal).apply {
                max = 100
                progress = pct
                progressTintList = android.content.res.ColorStateList.valueOf(Ui.LIME)
                progressBackgroundTintList = android.content.res.ColorStateList.valueOf(Color.parseColor("#33FFFFFF"))
            }
            card.addView(bar, LinearLayout.LayoutParams(-1, dp(8f)))

            scrim.addView(card, FrameLayout.LayoutParams(dp(500f), -2, Gravity.CENTER))
            root.addView(scrim, match())
            driverModal = scrim
            driverModalTitle = tView
            driverModalSub = sView
            driverModalBar = bar
            driverModalPct = pView
        } else {
            driverModalTitle?.text = title
            driverModalSub?.text = status
            driverModalBar?.progress = pct.coerceIn(0, 100)
            driverModalPct?.text = "${pct.coerceIn(0, 100)}%"
        }
    }

    private fun hideDriverProgress() {
        driverModal?.let { root.removeView(it) }
        driverModal = null
        driverModalTitle = null
        driverModalSub = null
        driverModalBar = null
        driverModalPct = null
    }

    private fun graphicsPage(): Nav.Page = Nav.Page("Graphics") { b ->
        b.go("preset", "GPU Driver", "Selected: ${GpuDriverManager.activeName(this)}") { gpuDriverPage() }
        val fpsVals = intArrayOf(30, 45, 60, 0)
        val curFps = GalvanConfig.gfx(this, "g_fps")
        val fpsIdx = fpsVals.indexOf(curFps).let { if (it >= 0) it else 2 }
        b.line(settingRow(this, "fps", "FPS limit", Choice(this, listOf("30 FPS", "45 FPS", "60 FPS", "Max"), fpsIdx) { idx ->
            GalvanConfig.put(this, "g_fps", fpsVals[idx])
        }, 420f))
        b.flag("boot", "2x Frame Gen", "g_fg_2x", true)
        b.line(Tile(this, "res", "Resolution & Textures", "720p World Cap · Sharp Characters + Bright Lighting") {})
        b.flag("fps", "FPS counter in game", "show_perf", true)
        b.flag("sound", "Game audio (XAudio2)", "game_audio", true)
    }

    private fun gpuDriverPage(): Nav.Page {
        if (!GpuDriverManager.liveLoaded) {
            GpuDriverManager.fetchOnlineLibrary {
                runOnUiThread { if (nav.depth > 0) nav.refresh() }
            }
        }
        return Nav.Page("GPU Driver") { b ->
            val curId = GpuDriverManager.activeId(this)
            val activeName = GpuDriverManager.activeName(this)
            val activeSrc = GpuDriverManager.activeSourceLabel(this)

            val activeBanner = Tile(this, "check", "Selected: $activeName", "$activeSrc · Active for next launch", sound = "select") {}
            activeBanner.selectedMark = true
            b.line(activeBanner)

            val sysTile = Tile(this, "preset", "System Default (Stock GPU)",
                if (curId == "system") "Currently selected · Built-in phone Vulkan driver" else "Tap to use built-in phone Vulkan driver", sound = "select") {
                GpuDriverManager.selectSystemDefault(this)
                Ui.toast(this, "Selected: System Default (Stock GPU)", false)
                nav.refresh()
            }
            sysTile.selectedMark = (curId == "system")
            b.line(sysTile)

            b.line(Tile(this, "folder", "Import GPU Driver (.zip / .so)",
                if (driverBusyText.isNotEmpty()) driverBusyText else if (curId.startsWith("custom_")) "Currently selected: $activeName" else "Pick a Turnip or Adreno driver from storage", sound = "select") {
                try {
                    startActivityForResult(
                        Intent(Intent.ACTION_OPEN_DOCUMENT).addCategory(Intent.CATEGORY_OPENABLE).setType("*/*"),
                        11
                    )
                } catch (_: Exception) {
                    Ui.toast(this, "No file picker found", false)
                }
            })

            val libSub = if (curId != "system" && !curId.startsWith("custom_"))
                "Currently selected: $activeName · Tap to browse all"
            else "1-tap download & auto-apply (Turnip / Adreno)"
            b.go("library", "Online Driver Library (${GpuDriverManager.liveLibrary.size})", libSub) {
                driverLibraryPage()
            }
            b.pad(1)
        }
    }

    private fun driverLibraryPage(): Nav.Page = Nav.Page("Driver Library") { b ->
        val curId = GpuDriverManager.activeId(this)
        val list = GpuDriverManager.liveLibrary
        val scroll = android.widget.ScrollView(this).apply { isVerticalScrollBarEnabled = true }
        val inner = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL }

        val refreshTile = Tile(this, "reset", "Refresh Online Driver Library",
            "${list.size} usable drivers ready · Tap to fetch latest Turnip & Qualcomm releases", sound = "select") {
            showDriverProgress("Updating Driver Library", "Fetching latest Turnip & Qualcomm releases...", 30, startNew = true)
            GpuDriverManager.fetchOnlineLibrary { fetched ->
                runOnUiThread {
                    hideDriverProgress()
                    Ui.toast(this, "Loaded ${fetched.size} drivers", false)
                    if (nav.depth > 0) nav.refresh()
                }
            }
        }
        inner.addView(refreshTile, LinearLayout.LayoutParams(-1, dp(66f)).apply { bottomMargin = dp(8f) })

        for (entry in list) {
            val installed = GpuDriverManager.installedSoFor(this, entry.id) != null
            val sub = when {
                curId == entry.id -> "Active · ${entry.note}"
                installed -> "Downloaded · Tap to apply"
                else -> "Tap to download & auto-apply · ${entry.note}"
            }
            val t = Tile(this, if (installed) "check" else "update", entry.name, sub, sound = "select") {
                showDriverProgress(
                    if (installed) "Setting Up Driver" else "Downloading GPU Driver",
                    if (installed) "Applying ${entry.name}..." else "Connecting for ${entry.name}...",
                    if (installed) 60 else 5,
                    startNew = true
                )
                GpuDriverManager.downloadAndApply(
                    this, entry,
                    onProgress = { pct, msg ->
                        runOnUiThread {
                            driverBusyText = msg
                            showDriverProgress(
                                if (pct >= 80) "Setting Up Driver" else "Downloading GPU Driver",
                                msg, pct
                            )
                        }
                    },
                    onComplete = { _, msg ->
                        runOnUiThread {
                            driverBusyText = ""
                            hideDriverProgress()
                            Ui.toast(this, msg, true)
                            if (nav.depth > 0) nav.refresh()
                        }
                    }
                )
            }
            t.selectedMark = (curId == entry.id)
            inner.addView(t, LinearLayout.LayoutParams(-1, dp(66f)).apply { bottomMargin = dp(8f) })
        }
        scroll.addView(inner, android.widget.FrameLayout.LayoutParams(-1, -2))
        b.addView(scroll, LinearLayout.LayoutParams(-1, 0, 1f))
    }

    private fun detailPage(): Nav.Page = Nav.Page("World detail") { b ->
        b.gfx("detail", "Textures", listOf("Low", "Medium", "High", "Ultra"), listOf(0, 1, 2, 3), "g_tex")
        b.gfx("eye", "Shadows", listOf("Off", "Low", "Medium", "High"), listOf(0, 1, 2, 3), "g_shadow")
        b.gfx("camera", "View distance", listOf("Near", "Medium", "Far", "Max"), listOf(0, 1, 2, 3), "g_view")
        b.gfx("ability2", "Effects", listOf("Low", "Medium", "High"), listOf(0, 1, 2), "g_fx")
        b.gfx("run", "Grass and foliage", listOf("Sparse", "Medium", "Full"), listOf(0, 1, 2), "g_foliage")
    }

    private fun effectsPage(): Nav.Page = Nav.Page("Effects and display") { b ->
        b.go("fx", "Screen effects", "") {
            Nav.Page("Screen effects") { s ->
                s.gfx("detail", "Anti-aliasing", listOf("Off", "FXAA"), listOf(0, 1), "g_aa")
                s.gfx("ult", "Bloom glow", listOf("Off", "On"), listOf(0, 1), "g_bloom")
                s.gfx("eye", "Ambient occlusion", listOf("Off", "On"), listOf(0, 1), "g_ao")
                s.flag("run", "Motion blur", "g_mblur", false)
                s.flag("camera", "Depth of field", "g_dof", false)
            }
        }
        b.go("res", "Sharpness", "") {
            Nav.Page("Sharpness") { s ->
                s.gfx("detail", "Anisotropic filtering", listOf("Off", "4x", "8x", "16x"), listOf(1, 4, 8, 16), "g_aniso")
                s.pick("eye", "Texture sharpness", listOf("Crisp", "Normal", "Soft", "Softest"), listOf(-50, 0, 75, 150), "g_lod", 0)
                s.gfx("fx", "Post processing", listOf("Low", "Medium", "High"), listOf(0, 1, 2), "g_post")
                s.pad(2)
            }
        }
        b.go("settings", "Display", "") {
            Nav.Page("Display") { s ->
                s.flag("swap", "V-Sync", "g_vsync", false)
                s.flag("fps", "High refresh screen", "high_hz", true)
                s.flag("fps", "FPS counter in game", "show_perf", true)
                s.pad(2)
            }
        }
        b.go("boot", "Start-up", "") {
            Nav.Page("Start-up") { s ->
                s.flag("sound", "Game audio (XAudio2)", "game_audio", true)
                s.pick("play", "Launch directly", listOf("Menu", "Adventure", "Sandbox", "Training"), listOf(0, 2, 3, 4), "start_mode", 3)
                s.flag("boot", "Faster start", "fast_boot", true)
                s.flag("play", "Skip Early Access & Notice", "auto_skip_intro", true)
                s.pick("fps", "Show the game at", listOf("20 FPS", "24 FPS", "30 FPS"), listOf(20, 24, 30), "ready_fps", 30)
            }
        }
        b.pad(1)
    }

    // ---------------- controls ----------------
    private val modeNames = listOf("Keyboard and mouse", "Gamepad", "Both", "Auto")

    private fun controlsPage(): Nav.Page = Nav.Page("Controls") { b ->
        b.go("layout", "Button layout", GalvanConfig.layoutPresets[GalvanConfig.int(this, "layout_preset", 4)]) {
            options("Button layout", "layout", GalvanConfig.layoutPresets.map { it to "" },
                { GalvanConfig.int(this, "layout_preset", 4) }) { GalvanConfig.put(this, "layout_preset", it) }
        }
        b.go("palette", "Button style", GalvanConfig.styleNames[GalvanConfig.int(this, "btn_style", 0).coerceIn(0, 3)]) {
            options("Button style", "palette", GalvanConfig.styleNames.map { it to "" },
                { GalvanConfig.int(this, "btn_style", 0) }) { GalvanConfig.put(this, "btn_style", it) }
        }
        b.line(Tile(this, "edit", "Move and resize buttons") { openEditor() })
        b.go("camera", "Camera and movement", "") { movePage() }
        b.go("keyboard", "Input type", modeNames[GalvanConfig.int(this, "input_mode", GalvanConfig.MODE_HYBRID)]) {
            val order = listOf(GalvanConfig.MODE_HYBRID, GalvanConfig.MODE_PAD, GalvanConfig.MODE_KBM, GalvanConfig.MODE_AUTO)
            options("Input type", "keyboard", listOf("Both (Recommended)" to "", "Gamepad" to "", "Keyboard and mouse" to "", "Auto" to ""),
                { order.indexOf(GalvanConfig.int(this, "input_mode", GalvanConfig.MODE_HYBRID)) }) { GalvanConfig.put(this, "input_mode", order[it]) }
        }
    }

    private fun movePage(): Nav.Page = Nav.Page("Camera and movement") { b ->
        b.go("camera", "Camera", "") {
            Nav.Page("Camera") { s ->
                s.slide("swap", "Left and right speed", "sens_x", 260, 40, 350, "%")
                s.slide("swap", "Up and down speed", "sens_y", 200, 40, 350, "%")
                s.flag("reset", "Invert up and down", "invert_y", false)
                s.pad(2)
            }
        }
        b.go("pad", "Joystick", "") {
            Nav.Page("Joystick") { s ->
                s.pick("touch", "Joystick position", listOf("Under thumb", "Fixed"), listOf(0, 1), "stick_type", 0)
                s.slide("swap", "Size", "stick_size", 100, 70, 150, "%")
                s.slide("lock", "Dead zone", "stick_dead", 18, 5, 40, "%")
                s.flag("run", "Push far to run", "auto_run", false)
                s.pad(1)
            }
        }
        b.go("touch", "Buttons and taps", "") {
            Nav.Page("Buttons and taps") { s ->
                s.slide("swap", "Button size", "ctrl_scale", 100, 70, 135, "%")
                s.slide("eye", "Button opacity", "ctrl_alpha", 75, 20, 100, "%")
                s.flag("touch", "Vibrate on press", "haptics", true)
                s.flag("use", "Tap the screen to click", "tap_click", true)
                s.flag("eye", "Show tap marker", "show_cursor", false)
            }
        }
        b.pad(2)
    }

    private fun openEditor() {
        val e = LayoutEditor(this) { closeEditor() }
        overlay = e
        e.alpha = 0f
        root.addView(e, match())
        e.animate().alpha(1f).setDuration(200).start()
    }

    private fun closeEditor() {
        overlay?.let { root.removeView(it) }
        overlay = null
    }

    // ---------------- files, sound, updates, about ----------------
    private fun filesPage(): Nav.Page = Nav.Page("Game files") { b ->
        val found = File(GalvanConfig.exePath(this)).exists()
        b.line(Tile(this, if (found) "check" else "close", if (found) "Game found" else "Game not found", if (found) "" else "Copy the game folder to Internal storage / galvan") { nav.refresh() })
        b.line(Tile(this, "folder", if (hasStorage()) "File access allowed" else "Allow file access") { askStorage() })
        b.pad(3)
    }

    private fun soundPage(): Nav.Page = Nav.Page("Sound") { b ->
        b.flag("music", "Music", "music_on", true) { if (GalvanConfig.bool(this, "music_on", true)) Sfx.startMusic(this) else Sfx.stopMusic(300) }
        b.slide("sound", "Music volume", "music_vol", 60, 0, 100, "%") { Sfx.applyVolume() }
        val own = Sfx.customMusic(this).exists()
        b.line(Tile(this, "library", "Choose your music", if (own) GalvanConfig.prefs(this).getString("music_name", "Your file") ?: "Your file" else "Ben 10 Themes (Random)") {
            try { startActivityForResult(Intent(Intent.ACTION_OPEN_DOCUMENT).addCategory(Intent.CATEGORY_OPENABLE).setType("audio/*"), 9) }
            catch (_: Exception) { Ui.toast(this, "No file picker found", false) }
        })
        if (own) b.line(Tile(this, "reset", "Use the original music") { Sfx.stopMusic(); Sfx.customMusic(this).delete(); Sfx.startMusic(this); nav.refresh() })
        b.go("ability", "Sound effects", "") {
            Nav.Page("Sound effects") { s ->
                s.flag("sound", "Sound effects", "sfx_on", true)
                s.slide("sound", "Effects volume", "sfx_vol", 80, 0, 100, "%")
                s.pad(3)
            }
        }
        b.pad(if (own) 0 else 1)
    }

    override fun onActivityResult(requestCode: Int, resultCode: Int, data: Intent?) {
        val uri = data?.data ?: return
        if (resultCode != RESULT_OK) return
        if (requestCode == 11) {
            var name = "Custom_Driver.zip"
            try {
                contentResolver.query(uri, arrayOf(android.provider.OpenableColumns.DISPLAY_NAME), null, null, null)?.use { if (it.moveToFirst()) name = it.getString(0) }
            } catch (_: Exception) {}
            showDriverProgress("Importing GPU Driver", "Extracting & setting up $name...", 55, startNew = true)
            Thread {
                val (_, msg) = GpuDriverManager.importFromUri(this, uri, name)
                runOnUiThread {
                    hideDriverProgress()
                    Ui.toast(this, msg, true)
                    if (setup != null && setupStep == 1) showSetup()
                    if (nav.depth > 0) nav.refresh()
                }
            }.start()
            return
        }
        if (requestCode != 9) return
        var name = "Your file"
        try {
            contentResolver.query(uri, arrayOf(android.provider.OpenableColumns.DISPLAY_NAME), null, null, null)?.use { if (it.moveToFirst()) name = it.getString(0) }
            Sfx.stopMusic()
            val tmp = File(filesDir, "music_tmp")
            contentResolver.openInputStream(uri)!!.use { i -> tmp.outputStream().use { o -> i.copyTo(o) } }
            tmp.renameTo(Sfx.customMusic(this))
            GalvanConfig.prefs(this).edit().putString("music_name", name).apply()
            GalvanConfig.put(this, "music_on", true)
            Sfx.startMusic(this)
        } catch (_: Exception) { Ui.toast(this, "That file could not be read", true) }
        if (nav.depth > 0) nav.refresh()
    }

    private fun updatePage(): Nav.Page = Nav.Page("Updates") { b ->
        b.line(Tile(this, "update", "Check for updates", updateNote.ifEmpty { "Version ${UpdateChannel.currentVersion(this)}" }, sound = "select") { checkUpdate(true) })
        if (UpdateChannel.STORE_URL.startsWith("https://")) b.line(Tile(this, "open", "Release page") { open(UpdateChannel.STORE_URL) }) else b.line(Tile(this, "info", "Update channel disabled", "Configure GALVAN_UPDATE_API_URL in gradle.properties to enable") {})
        b.pad(3)
    }

    private fun LinearLayout.scrollItems(build: (LinearLayout) -> Unit) {
        val sv = android.widget.ScrollView(context).apply {
            isVerticalScrollBarEnabled = true
            overScrollMode = View.OVER_SCROLL_IF_CONTENT_SCROLLS
        }
        val inner = LinearLayout(context).apply { orientation = LinearLayout.VERTICAL }
        build(inner)
        sv.addView(inner, android.widget.FrameLayout.LayoutParams(-1, -2))
        addView(sv, LinearLayout.LayoutParams(-1, 0, 1f))
    }

    private fun LinearLayout.row(v: View) =
        addView(v, LinearLayout.LayoutParams(-1, dp(56f)).apply { topMargin = dp(8f) })

    private fun copyText(text: String, toastMsg: String) {
        try {
            val cm = getSystemService(CLIPBOARD_SERVICE) as android.content.ClipboardManager
            cm.setPrimaryClip(android.content.ClipData.newPlainText("Galvan", text))
            Ui.toast(this, toastMsg, false)
        } catch (_: Exception) {}
    }

    private fun shareTraceLog() {
        val logFile = File("/storage/emulated/0/galvan/recomp_trace.log")
        if (!logFile.exists() || logFile.length() == 0L) {
            Ui.toast(this, "No recomp_trace.log found yet — launch the game first", true)
            return
        }
        try {
            val all = logFile.readText()
            val tail = if (all.length > 12000) all.takeLast(12000) else all
            val share = Intent(Intent.ACTION_SEND).apply {
                type = "text/plain"
                putExtra(Intent.EXTRA_SUBJECT, "Ben 10 Galvan recomp_trace.log (${UpdateChannel.currentVersion(this@MainActivity)})")
                putExtra(Intent.EXTRA_TEXT, "Ben 10 Galvan Log (${UpdateChannel.currentVersion(this@MainActivity)})\n\n$tail")
            }
            startActivity(Intent.createChooser(share, "Share recomp_trace.log"))
        } catch (_: Exception) {
            copyText(logFile.absolutePath, "Log path copied")
        }
    }

    private fun aboutPage(): Nav.Page = Nav.Page("About") { b ->
        b.scrollItems { s ->
            s.row(Tile(this, "info", "Open-Source Android Port", "ARM64 runtime & launcher · Not an official release.", primary = true) {})
            s.row(Tile(this, "open", "Share recomp_trace.log", "Export your latest runtime trace log") { shareTraceLog() })
            s.row(Tile(this, "folder", "Log File Path", "/storage/emulated/0/galvan/recomp_trace.log (tap to copy)") {
                copyText("/storage/emulated/0/galvan/recomp_trace.log", "Log path copied")
            })
            s.row(Tile(this, "info", "Original PC Version (Haez)", "Credits & links for PC creator @haezdev") { nav.push(pcCreditsPage()) })
            s.row(Tile(this, "library", "Open Source Licenses", "Box64, libadrenotools, Mesa Turnip & third-party notices") { nav.push(librariesPage()) })
            s.row(Tile(this, "settings", "Run Setup Wizard", "Permissions, custom GPU driver & performance options") { setupStep = 0; showSetup() })
        }
    }

    private fun pcCreditsPage(): Nav.Page = Nav.Page("Original PC Version") { b ->
        b.scrollItems { s ->
            s.row(Tile(this, "info", "GALVAN (PC) by Haez (@haezdev)", "Indie Ben 10 fan game developed in Unreal Engine") {})
            s.row(Tile(this, "web", "itch.io — GALVAN by Haez", "Windows builds & launcher info") { open("https://itch.io/search?q=galvan+haez") })
            s.row(Tile(this, "web", "Game Jolt — Galvan", "Devlogs, updates, and community links") { open("https://gamejolt.com/search?q=galvan+haez") })
            s.row(Tile(this, "send", "X — HAEZ (@haezdev)", "Progress notes & indie projects") { open("https://x.com/haezdev") })
            s.row(Tile(this, "info", "Official Franchise Notice", "Ben 10 & the Galvan species belong to Cartoon Network.") {})
        }
    }

    private fun librariesPage(): Nav.Page = Nav.Page("Open Source & Tech") { b ->
        b.scrollItems { s ->
            s.row(Tile(this, "boot", "Box64 (ptitSeb)", "ARM64 x86_64 DynaRec Turbo engine · MIT") {})
            s.row(Tile(this, "gfx", "libadrenotools (bylaws)", "Android Vulkan custom driver & WSI loader · MIT") {})
            s.row(Tile(this, "gfx", "Mesa Turnip (Freedreno)", "Open-source Adreno Vulkan driver · MIT") {})
            s.row(Tile(this, "fx", "Vulkan 2x Frame Generation", "Ultra-light 2-tap temporal blend compute shader") {})
            s.row(Tile(this, "settings", "Unicorn Engine and QEMU", "CPU emulation components · GPL-2.0") {})
            s.row(Tile(this, "settings", "Kotlin", "JetBrains · Apache-2.0") {})
            s.row(Tile(this, "pad", "Game-icons.net", "Lorc, Delapouite and others · CC BY 3.0") {})
            s.row(Tile(this, "palette", "Material Symbols, Barlow Condensed", "Apache-2.0, SIL OFL 1.1") {})
            s.row(Tile(this, "sound", "UI SFX", "Romain Simon · CC0") {})
        }
    }

    // ---------------- permissions and launch ----------------
    private fun hasStorage(): Boolean =
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) Environment.isExternalStorageManager()
        else checkSelfPermission(Manifest.permission.READ_EXTERNAL_STORAGE) == PackageManager.PERMISSION_GRANTED

    private fun askStorage() {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
            try { startActivity(Intent(Settings.ACTION_MANAGE_APP_ALL_FILES_ACCESS_PERMISSION, Uri.parse("package:$packageName"))) }
            catch (_: Exception) { startActivity(Intent(Settings.ACTION_MANAGE_ALL_FILES_ACCESS_PERMISSION)) }
        } else requestPermissions(arrayOf(Manifest.permission.READ_EXTERNAL_STORAGE, Manifest.permission.WRITE_EXTERNAL_STORAGE), 8)
    }

    override fun onRequestPermissionsResult(requestCode: Int, permissions: Array<out String>, grantResults: IntArray) {
        if (nav.depth == 0) buildHome() else nav.refresh()
        setup?.let { showSetup() }
    }

    private fun launchGame() {
        if (launching || gate != null) return
        launching = true
        if (EngineState.booted) Sfx.stopMusic(200L)
        root.animate().alpha(0f).setDuration(220).withEndAction {
            startActivity(Intent(this, NativePlayActivity::class.java)
                .addFlags(Intent.FLAG_ACTIVITY_REORDER_TO_FRONT)
                .putExtra("exe_path", GalvanConfig.exePath(this)))
            @Suppress("DEPRECATION") overridePendingTransition(android.R.anim.fade_in, android.R.anim.fade_out)
        }.start()
    }
}
