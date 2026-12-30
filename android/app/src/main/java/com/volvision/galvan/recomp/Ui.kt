package com.volvision.galvan.recomp

import android.content.Context
import android.graphics.*
import android.graphics.drawable.Drawable
import android.view.Gravity
import android.view.HapticFeedbackConstants
import android.view.KeyEvent
import android.view.MotionEvent
import android.view.View
import android.view.animation.DecelerateInterpolator
import android.widget.LinearLayout
import android.widget.TextView
import kotlin.math.*

/** One flat theme for every screen: solid fills, cut corners, controller focus outlines. */
object Ui {
    val LIME = Color.parseColor("#A8F232")
    val GREEN = LIME
    val TEXT = Color.parseColor("#F4FBF0")
    val SUB = Color.parseColor("#A9BFAE")
    val INK = Color.parseColor("#08160C")
    val BG = Color.parseColor("#07130B")
    val TILE = Color.parseColor("#B3102418")
    val TILE_HI = Color.parseColor("#F21B3A26")
    val TRACK = Color.parseColor("#99000000")
    val RED = Color.parseColor("#FF7A6B")

    fun dp(c: Context, v: Float) = v * c.resources.displayMetrics.density
    fun dpi(c: Context, v: Float) = dp(c, v).roundToInt()

    private val faces = HashMap<String, Typeface>()
    private fun font(c: Context, name: String): Typeface = faces.getOrPut(name) {
        try { Typeface.createFromAsset(c.assets, "fonts/$name.ttf") } catch (_: Throwable) { Typeface.create("sans-serif-condensed", Typeface.BOLD) }
    }
    fun bold(c: Context) = font(c, "bold")
    fun semi(c: Context) = font(c, "semi")
    fun medium(c: Context) = font(c, "medium")

    fun text(c: Context, s: String, sp: Float, color: Int = TEXT, face: Typeface = semi(c)) = TextView(c).apply {
        text = s; textSize = sp; setTextColor(color); typeface = face; includeFontPadding = false
    }

    fun icon(c: Context, name: String): Drawable? {
        val id = c.resources.getIdentifier("i_$name", "drawable", c.packageName)
        return if (id == 0) null else c.getDrawable(id)?.mutate()
    }

    fun drawIcon(canvas: Canvas, d: Drawable?, cx: Float, cy: Float, size: Float, color: Int) {
        if (d == null) return
        d.setTint(color); d.alpha = Color.alpha(color)
        d.setBounds((cx - size / 2).toInt(), (cy - size / 2).toInt(), (cx + size / 2).toInt(), (cy + size / 2).toInt())
        d.draw(canvas)
    }

    /** A rectangle with gently rounded corners, the shape used by every tile and button. */
    fun cut(path: Path, l: Float, t: Float, r: Float, b: Float, k: Float) {
        path.reset()
        val c = k * 0.45f
        path.addRoundRect(l, t, r, b, c, c, Path.Direction.CW)
    }

    fun art(c: Context, name: String): Bitmap? = try {
        c.assets.open("art/$name.jpg").use { BitmapFactory.decodeStream(it) }
    } catch (_: Exception) { null }

    /** Stretches the artwork cleanly edge-to-edge to fill the entire screen with no clipped corners or sidebars. */
    fun fullArt(canvas: Canvas, b: Bitmap, w: Float, h: Float, p: Paint) {
        p.shader = null; p.color = Color.WHITE; p.isFilterBitmap = true
        canvas.drawBitmap(b, null, RectF(0f, 0f, w, h), p)
    }

    fun mark(c: Context): Bitmap? = try { c.assets.open("art/mark.png").use { BitmapFactory.decodeStream(it) } } catch (_: Exception) { null }

    fun drawFocusRing(canvas: Canvas, path: Path, p: Paint, c: Context, color: Int = LIME) {
        val prevStyle = p.style
        val prevStroke = p.strokeWidth
        p.style = Paint.Style.STROKE
        p.strokeWidth = dp(c, 3f)
        p.color = color
        canvas.drawPath(path, p)
        p.style = prevStyle
        p.strokeWidth = prevStroke
    }

    fun press(v: View, sound: String = "tap", onClick: () -> Unit) {
        v.isClickable = true
        v.isFocusable = true
        v.setOnTouchListener { view, e ->
            when (e.actionMasked) {
                MotionEvent.ACTION_DOWN -> view.animate().scaleX(0.97f).scaleY(0.97f).alpha(0.85f).setDuration(70).start()
                MotionEvent.ACTION_UP, MotionEvent.ACTION_CANCEL ->
                    view.animate().scaleX(1f).scaleY(1f).alpha(1f).setDuration(160).setInterpolator(DecelerateInterpolator()).start()
            }
            false
        }
        v.setOnClickListener { Sfx.play(sound); v.performHapticFeedback(HapticFeedbackConstants.VIRTUAL_KEY); onClick() }
    }

    private var activeToast: View? = null
    private var toastHideTask: Runnable? = null

    /** Galvan-styled floating notification pill matching the dark-emerald & lime UI (replaces default white Android Toast). */
    fun toast(c: Context, message: String, long: Boolean = false) {
        val act = c as? android.app.Activity
        if (act == null) {
            android.widget.Toast.makeText(c, message, if (long) android.widget.Toast.LENGTH_LONG else android.widget.Toast.LENGTH_SHORT).show()
            return
        }
        act.runOnUiThread {
            val decor = act.window?.decorView as? android.widget.FrameLayout ?: return@runOnUiThread
            toastHideTask?.let { decor.removeCallbacks(it) }
            activeToast?.let { prev ->
                prev.animate().cancel()
                try { decor.removeView(prev) } catch (_: Throwable) {}
            }
            val pill = LinearLayout(act).apply {
                orientation = LinearLayout.HORIZONTAL
                gravity = Gravity.CENTER_VERTICAL
                setPadding(dpi(act, 16f), dpi(act, 10f), dpi(act, 18f), dpi(act, 10f))
                background = android.graphics.drawable.GradientDrawable().apply {
                    setColor(Color.parseColor("#F20A1A10"))
                    setStroke(dpi(act, 1.5f), LIME)
                    cornerRadius = dp(act, 24f)
                }
                elevation = dp(act, 14f)
            }
            mark(act)?.let { bmp ->
                val iv = android.widget.ImageView(act).apply { setImageBitmap(bmp) }
                pill.addView(iv, LinearLayout.LayoutParams(dpi(act, 22f), dpi(act, 22f)).apply { marginEnd = dpi(act, 10f) })
            }
            val tv = text(act, message, 14.5f, TEXT, semi(act)).apply { maxLines = 2 }
            pill.addView(tv, LinearLayout.LayoutParams(-2, -2))

            val lp = android.widget.FrameLayout.LayoutParams(-2, -2, Gravity.BOTTOM or Gravity.CENTER_HORIZONTAL).apply {
                bottomMargin = dpi(act, 26f)
                marginStart = dpi(act, 24f)
                marginEnd = dpi(act, 24f)
            }
            pill.alpha = 0f
            pill.translationY = dp(act, 18f)
            decor.addView(pill, lp)
            activeToast = pill
            pill.animate().alpha(1f).translationY(0f).setDuration(180L).setInterpolator(DecelerateInterpolator(1.6f)).start()

            val hide = Runnable {
                pill.animate().alpha(0f).translationY(dp(act, 10f)).setDuration(220L).withEndAction {
                    try { decor.removeView(pill) } catch (_: Throwable) {}
                    if (activeToast === pill) activeToast = null
                }.start()
            }
            toastHideTask = hide
            decor.postDelayed(hide, if (long) 3200L else 2100L)
        }
    }
}

/** Menu tile: icon, title and an optional line under it. Supports touch and controller focus. */
class Tile(c: Context, private val iconName: String, title: String, note: String = "", private val primary: Boolean = false,
           sound: String = "nav", onClick: () -> Unit) : View(c) {
    var title = title; set(v) { field = v; invalidate() }
    var note = note; set(v) { field = v; invalidate() }
    var selectedMark = false; set(v) { field = v; invalidate() }
    private val p = Paint(Paint.ANTI_ALIAS_FLAG)
    private val path = Path()
    private val ic = Ui.icon(c, iconName)
    private val check = Ui.icon(c, "check")

    init { Ui.press(this, sound) { onClick() } }

    override fun onFocusChanged(gainFocus: Boolean, direction: Int, previouslyFocusedRect: Rect?) {
        super.onFocusChanged(gainFocus, direction, previouslyFocusedRect)
        invalidate()
    }

    override fun onDraw(canvas: Canvas) {
        val w = width.toFloat(); val h = height.toFloat()
        val inset = if (isFocused) Ui.dp(context, 1.5f) else 0f
        Ui.cut(path, inset, inset, w - inset, h - inset, min(h * 0.28f, Ui.dp(context, 18f)))
        p.style = Paint.Style.FILL
        p.color = if (primary) Ui.LIME else if (selectedMark || isFocused) Ui.TILE_HI else Ui.TILE
        canvas.drawPath(path, p)
        val fg = if (primary) Ui.INK else Ui.TEXT
        val isz = min(h * 0.46f, Ui.dp(context, if (primary) 36f else 28f))
        val ix = Ui.dp(context, 16f) + isz / 2
        Ui.drawIcon(canvas, ic, ix, h / 2, isz, if (primary) Ui.INK else Ui.LIME)
        val tx = ix + isz / 2 + Ui.dp(context, 14f)
        val room = w - tx - Ui.dp(context, if (selectedMark) 40f else 10f)
        p.typeface = Ui.bold(context); p.color = fg; p.textAlign = Paint.Align.LEFT
        p.textSize = min(h * (if (primary) 0.38f else 0.34f), Ui.dp(context, if (primary) 28f else 21f))
        while (p.measureText(title) > room && p.textSize > 10f) p.textSize -= 1f
        val two = note.isNotEmpty() && h > Ui.dp(context, 40f)
        val ty = if (two) h / 2 - Ui.dp(context, 1f) else h / 2 - (p.ascent() + p.descent()) / 2
        canvas.drawText(title, tx, ty, p)
        if (two) {
            p.typeface = Ui.medium(context); p.color = if (primary) Color.parseColor("#CC08160C") else Ui.SUB
            p.textSize = Ui.dp(context, 13f)
            while (p.measureText(note) > room && p.textSize > 10f) p.textSize -= 1f
            canvas.drawText(note, tx, h / 2 + Ui.dp(context, 15f), p)
        }
        if (selectedMark) Ui.drawIcon(canvas, check, w - Ui.dp(context, 24f), h / 2, Ui.dp(context, 22f), Ui.LIME)
        if (isFocused) Ui.drawFocusRing(canvas, path, p, context, if (primary) Ui.TEXT else Ui.LIME)
    }
}

/** A button of the bar at the bottom of the home screen: icon over its name. */
class DockItem(c: Context, icon: String, private val title: String, onClick: () -> Unit) : View(c) {
    private val p = Paint(Paint.ANTI_ALIAS_FLAG)
    private val path = Path()
    private val ic = Ui.icon(c, icon)
    init { Ui.press(this, "nav") { onClick() } }

    override fun onFocusChanged(gainFocus: Boolean, direction: Int, previouslyFocusedRect: Rect?) {
        super.onFocusChanged(gainFocus, direction, previouslyFocusedRect)
        invalidate()
    }

    override fun onDraw(canvas: Canvas) {
        val w = width.toFloat(); val h = height.toFloat()
        val inset = if (isFocused) Ui.dp(context, 1.5f) else 0f
        Ui.cut(path, inset, inset, w - inset, h - inset, Ui.dp(context, 18f))
        p.style = Paint.Style.FILL
        p.color = if (isFocused) Ui.TILE_HI else Ui.TILE
        canvas.drawPath(path, p)
        Ui.drawIcon(canvas, ic, w / 2, h * 0.38f, h * 0.38f, Ui.LIME)
        p.color = Ui.TEXT; p.typeface = Ui.bold(context); p.textAlign = Paint.Align.CENTER; p.textSize = Ui.dp(context, 16f)
        canvas.drawText(title, w / 2, h * 0.84f, p)
        if (isFocused) Ui.drawFocusRing(canvas, path, p, context, Ui.LIME)
    }
}

/** A row of choices; the lime block slides to the picked one. Supports touch and controller D-pad. */
class Choice(c: Context, private val labels: List<String>, initial: Int, private val onPick: (Int) -> Unit) : View(c) {
    private var index = initial
    private var pos = initial.toFloat()
    private val p = Paint(Paint.ANTI_ALIAS_FLAG)
    private val path = Path()

    init { isFocusable = true }

    override fun onFocusChanged(gainFocus: Boolean, direction: Int, previouslyFocusedRect: Rect?) {
        super.onFocusChanged(gainFocus, direction, previouslyFocusedRect)
        invalidate()
    }

    private fun select(i: Int) {
        val clamped = i.coerceIn(0, labels.size - 1)
        Sfx.play("toggle"); performHapticFeedback(HapticFeedbackConstants.CLOCK_TICK)
        index = clamped
        android.animation.ValueAnimator.ofFloat(pos, clamped.toFloat()).setDuration(180).apply {
            interpolator = DecelerateInterpolator(1.6f); addUpdateListener { pos = it.animatedValue as Float; invalidate() }; start()
        }
        onPick(clamped)
    }

    override fun onKeyDown(keyCode: Int, event: KeyEvent?): Boolean {
        when (keyCode) {
            KeyEvent.KEYCODE_DPAD_LEFT -> { select(index - 1); return true }
            KeyEvent.KEYCODE_DPAD_RIGHT -> { select(index + 1); return true }
            KeyEvent.KEYCODE_BUTTON_A, KeyEvent.KEYCODE_DPAD_CENTER, KeyEvent.KEYCODE_ENTER -> {
                select((index + 1) % labels.size); return true
            }
        }
        return super.onKeyDown(keyCode, event)
    }

    override fun onDraw(canvas: Canvas) {
        val w = width.toFloat(); val h = height.toFloat(); val cell = w / labels.size
        p.style = Paint.Style.FILL
        p.color = Ui.TRACK; Ui.cut(path, 0f, 0f, w, h, h * 0.25f); canvas.drawPath(path, p)
        if (index >= 0) { p.color = Ui.LIME; Ui.cut(path, pos * cell + 3, 3f, (pos + 1) * cell - 3, h - 3, h * 0.2f); canvas.drawPath(path, p) }
        p.textAlign = Paint.Align.CENTER; p.typeface = Ui.bold(context)
        labels.forEachIndexed { i, s ->
            p.textSize = h * 0.42f
            while (p.measureText(s) > cell - 8 && p.textSize > 10f) p.textSize -= 1f
            p.color = if (i == index) Ui.INK else Ui.SUB
            canvas.drawText(s, (i + 0.5f) * cell, h / 2 - (p.ascent() + p.descent()) / 2, p)
        }
        if (isFocused) {
            Ui.cut(path, 1.5f, 1.5f, w - 1.5f, h - 1.5f, h * 0.25f)
            Ui.drawFocusRing(canvas, path, p, context, Ui.LIME)
        }
    }

    override fun onTouchEvent(e: MotionEvent): Boolean {
        if (e.actionMasked == MotionEvent.ACTION_UP) {
            val i = (e.x / (width / labels.size.toFloat())).toInt().coerceIn(0, labels.size - 1)
            select(i)
        }
        return true
    }
}

/** Value bar with a flat handle. Supports touch and controller D-pad left/right. */
class Slider(c: Context, private val minV: Int, private val maxV: Int, initial: Int, private val unit: String, private val onChange: (Int) -> Unit) : View(c) {
    private var v = initial.coerceIn(minV, maxV)
    private val p = Paint(Paint.ANTI_ALIAS_FLAG)
    private fun end() = width - Ui.dp(context, 60f)

    init { isFocusable = true }

    override fun onFocusChanged(gainFocus: Boolean, direction: Int, previouslyFocusedRect: Rect?) {
        super.onFocusChanged(gainFocus, direction, previouslyFocusedRect)
        invalidate()
    }

    override fun onKeyDown(keyCode: Int, event: KeyEvent?): Boolean {
        val step = max(1, (maxV - minV) / 20)
        when (keyCode) {
            KeyEvent.KEYCODE_DPAD_LEFT -> {
                val n = (v - step).coerceIn(minV, maxV)
                if (n != v) { v = n; Sfx.play("toggle"); invalidate(); onChange(v) }
                return true
            }
            KeyEvent.KEYCODE_DPAD_RIGHT -> {
                val n = (v + step).coerceIn(minV, maxV)
                if (n != v) { v = n; Sfx.play("toggle"); invalidate(); onChange(v) }
                return true
            }
        }
        return super.onKeyDown(keyCode, event)
    }

    override fun onDraw(canvas: Canvas) {
        val h = height.toFloat(); val y = h / 2; val end = end(); val t = Ui.dp(context, 4f)
        val x = end * (v - minV) / (maxV - minV).toFloat()
        p.style = Paint.Style.FILL
        p.color = Ui.TRACK; canvas.drawRect(0f, y - t, end, y + t, p)
        p.color = Ui.LIME; canvas.drawRect(0f, y - t, x, y + t, p)
        p.color = if (isFocused) Ui.LIME else Ui.TEXT
        val hw = Ui.dp(context, if (isFocused) 7f else 5f); val hx = x.coerceIn(hw, end - hw)
        canvas.drawRect(hx - hw, y - Ui.dp(context, 13f), hx + hw, y + Ui.dp(context, 13f), p)
        p.textAlign = Paint.Align.RIGHT; p.typeface = Ui.bold(context); p.textSize = Ui.dp(context, 17f)
        canvas.drawText("$v$unit", width.toFloat(), y - (p.ascent() + p.descent()) / 2, p)
    }
    override fun onTouchEvent(e: MotionEvent): Boolean {
        val n = (minV + (e.x / end()).coerceIn(0f, 1f) * (maxV - minV)).roundToInt()
        if (e.actionMasked != MotionEvent.ACTION_CANCEL && n != v) { v = n; invalidate(); onChange(v) }
        if (e.actionMasked == MotionEvent.ACTION_UP) Sfx.play("toggle")
        return true
    }
}

/** A settings line: icon and title on the left, its control on the right. */
fun settingRow(c: Context, icon: String, title: String, control: View, controlDp: Float): LinearLayout {
    val box = LinearLayout(c).apply { orientation = LinearLayout.HORIZONTAL; gravity = Gravity.CENTER_VERTICAL }
    val bg = object : android.graphics.drawable.Drawable() {
        val p = Paint(Paint.ANTI_ALIAS_FLAG); val path = Path()
        override fun draw(canvas: Canvas) {
            val b = bounds; p.color = Ui.TILE
            Ui.cut(path, b.left.toFloat(), b.top.toFloat(), b.right.toFloat(), b.bottom.toFloat(), Ui.dp(c, 12f)); canvas.drawPath(path, p)
        }
        override fun setAlpha(alpha: Int) {}
        override fun setColorFilter(cf: ColorFilter?) {}
        @Deprecated("Deprecated in Java") override fun getOpacity() = PixelFormat.TRANSLUCENT
    }
    box.background = bg
    box.setPadding(Ui.dpi(c, 16f), 0, Ui.dpi(c, 16f), 0)
    val iv = android.widget.ImageView(c).apply { setImageDrawable(Ui.icon(c, icon)); setColorFilter(Ui.LIME) }
    box.addView(iv, LinearLayout.LayoutParams(Ui.dpi(c, 24f), Ui.dpi(c, 24f)))
    box.addView(Ui.text(c, title, 17f).apply { setPadding(Ui.dpi(c, 12f), 0, Ui.dpi(c, 8f), 0) }, LinearLayout.LayoutParams(0, -2, 1f))
    box.addView(control, LinearLayout.LayoutParams(Ui.dpi(c, controlDp), Ui.dpi(c, 34f)))
    return box
}

/** Clean, transparent FPS readout with no dark background box. */
class FpsView(c: Context) : View(c) {
    var fps = 0; set(v) { if (field != v) { field = v; invalidate() } }
    private val p = Paint(Paint.ANTI_ALIAS_FLAG)
    override fun onMeasure(w: Int, h: Int) = setMeasuredDimension(Ui.dpi(context, 84f), Ui.dpi(context, 26f))
    override fun onDraw(canvas: Canvas) {
        val h = height.toFloat()
        p.typeface = Ui.bold(context)
        p.setShadowLayer(4f, 0f, 1f, Color.BLACK)
        p.textAlign = Paint.Align.LEFT; p.textSize = h * 0.78f; p.color = Ui.LIME
        val base = h / 2 - (p.ascent() + p.descent()) / 2
        val num = "$fps"
        canvas.drawText(num, 2f, base, p)
        val nw = p.measureText(num)
        p.textSize = h * 0.50f; p.color = Ui.TEXT
        canvas.drawText(" FPS", 2f + nw, base, p)
        p.clearShadowLayer()
    }
}
