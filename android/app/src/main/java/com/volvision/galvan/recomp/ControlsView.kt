package com.volvision.galvan.recomp

import android.content.Context
import android.graphics.*
import android.os.SystemClock
import android.view.HapticFeedbackConstants
import android.view.MotionEvent
import android.view.View
import com.volvision.galvan.recomp.GalvanConfig.Control
import com.volvision.galvan.recomp.GalvanConfig.Kind
import kotlin.math.*

/** Where the touch controls send their input. The game screen implements this with the native bridge. */
interface InputSink {
    fun key(vk: Int, down: Boolean)
    fun gamepad(buttons: Int, lt: Int, rt: Int)
    fun sticks(lx: Int, ly: Int, rx: Int, ry: Int)
    fun mouseButton(button: Int, down: Boolean)
    fun look(dx: Float, dy: Float)
    fun click(x: Float, y: Float)
    fun menu()
    /** Moves the game's mouse pointer without pressing. */
    fun hover(x: Float, y: Float)
    fun touchMouse(action: Int, x: Float, y: Float) {}
    /** Menu hooks so controller D-pad/A/B work seamlessly on UE5 menus without affecting gameplay. */
    fun onDpadMenuHook() {}
    fun onConfirmMenuHook() {}
    fun onBackMenuHook() {}
}

/**
 * All touch controls in one view, so every finger is tracked on its own:
 * move with the left thumb, swipe to turn the camera, and hold attack while turning.
 * With [sink] == null the view is the layout editor.
 */
class ControlsView(c: Context, private val sink: InputSink?) : View(c) {
    class Item(val def: Control, var l: GalvanConfig.Layout) {
        var cx = 0f; var cy = 0f; var r = 0f
        var pressed = 0
        var downAt = 0L
        var pending: Runnable? = null
    }
    private class Finger(var item: Item?, val role: Int, val x0: Float, val y0: Float, val t0: Long) {
        var x = x0; var y = y0; var moved = false; var dir = -1
    }
    private val BUTTON = 0; private val STICK = 1; private val LOOK = 2; private val EDIT = 3

    val items = GalvanConfig.controls.map { Item(it, GalvanConfig.layout(c, it)) }
    private val fingers = HashMap<Int, Finger>()
    private val keyCount = HashMap<Int, Int>()
    private var padMask = 0; private var lt = 0; private var rt = 0
    private var lx = 0; private var ly = 0; private var rx = 0; private var ry = 0
    private var lastLookAt = 0L
    private var sprint = false
    private var stickX = 0f; private var stickY = 0f
    private val p = Paint(Paint.ANTI_ALIAS_FLAG)
    private val path = Path()

    var selected: Item? = null
    /** What "Auto" means right now: the game screen sets gamepad once the game reads a controller. */
    var autoPad = false
        set(v) { if (field != v) { releaseAll(); field = v; reload() } }
    private var style = 0
    private var gridOn = false
    var showHidden = false; set(v) { field = v; invalidate() }
    /** Mouse mode: a finger drags an arrow like a laptop touchpad and a tap clicks where the arrow is. */
    var pointer = false; set(v) { field = v; releaseAll(); if (v) { px = width / 2f; py = height / 2f; sink?.hover(px, py) }; invalidate() }
    private var px = 0f; private var py = 0f
    private val escPill = RectF(); private val enterPill = RectF()
    private var escFlash = 0L; private var enterFlash = 0L
    private val TRACK = 4
    private var lastHoverAt = 0L
    private val icons = HashMap<String, android.graphics.drawable.Drawable?>()
    var onSelect: ((Item?) -> Unit)? = null
    var hideAll = false; set(v) { field = v; releaseAll(); invalidate() }
    var cursorX = -1f; private var cursorY = -1f; private var cursorAt = 0L

    private var mode = 0; private var opacity = 0.7f; private var scale = 1f; private var fixedStick = false
    private var stickScale = 1f; private var deadZone = 0.18f; private var haptics = true; private var autoRun = true
    private var showCursor = false; private var tapClick = true

    init { reload() }

    fun reload() {
        val c = context
        val chosen = GalvanConfig.int(c, "input_mode", GalvanConfig.MODE_AUTO)
        mode = if (chosen != GalvanConfig.MODE_AUTO) chosen else if (autoPad) GalvanConfig.MODE_PAD else GalvanConfig.MODE_KBM
        style = GalvanConfig.int(c, "btn_style", 0).coerceIn(0, 3)
        gridOn = GalvanConfig.bool(c, "edit_grid", false)
        opacity = GalvanConfig.int(c, "ctrl_alpha", 75) / 100f
        scale = GalvanConfig.int(c, "ctrl_scale", 100) / 100f
        fixedStick = GalvanConfig.int(c, "stick_type", 0) == 1
        stickScale = GalvanConfig.int(c, "stick_size", 100) / 100f
        deadZone = GalvanConfig.int(c, "stick_dead", 18) / 100f
        haptics = GalvanConfig.bool(c, "haptics", true)
        autoRun = GalvanConfig.bool(c, "auto_run", false)
        showCursor = GalvanConfig.bool(c, "show_cursor", false)
        tapClick = GalvanConfig.bool(c, "tap_click", true)
        items.forEach { it.l = GalvanConfig.layout(c, it.def) }
        place()
        invalidate()
    }

    override fun onSizeChanged(w: Int, h: Int, ow: Int, oh: Int) = place()

    private fun place() {
        if (width == 0) return
        for (i in items) {
            val system = i.def.id == "MENU"
            i.r = height * i.l.size * (if (system) 1f else scale) * 0.46f
            i.cx = (i.l.x * width).coerceIn(i.r * 0.6f, width - i.r * 0.6f)
            i.cy = (i.l.y * height).coerceIn(i.r * 0.6f, height - i.r * 0.6f)
        }
    }

    private fun stickRadius() = height * 0.17f * stickScale
    private fun stickHome(): PointF = PointF(width * 0.14f, height * 0.73f)

    private fun hit(x: Float, y: Float): Item? {
        var best: Item? = null; var bestD = 1.12f
        for (i in items) {
            if (sink != null && (!i.l.visible || ((hideAll || pointer) && i.def.id != "MENU" && i.def.id != "MOUSE"))) continue
            if (sink == null && !i.l.visible && !showHidden) continue
            val d = max(abs(x - i.cx), abs(y - i.cy)) * 0.7f / i.r + hypot(x - i.cx, y - i.cy) * 0.3f / i.r
            if (d < bestD) { bestD = d; best = i }
        }
        return best
    }

    // ---------------- sending ----------------
    private fun key(vk: Int, down: Boolean) {
        val n = keyCount[vk] ?: 0
        if (down) { keyCount[vk] = n + 1; if (n == 0) sink?.key(vk, true) }
        else if (n > 0) { keyCount[vk] = n - 1; if (n == 1) sink?.key(vk, false) }
    }

    private fun pad(mask: Int, down: Boolean) {
        padMask = if (down) padMask or mask else padMask and mask.inv()
        sink?.gamepad(padMask, lt, rt)
    }

    /** One press sends one input: keyboard/mouse or gamepad, never both (unless Hybrid is picked). */
    private fun press(i: Item, down: Boolean) {
        val d = i.def
        val custom = i.l.key
        val vk = if (custom >= 0) custom else d.vk
        val mouse = if (custom >= 0) -1 else d.mouse
        val hasPad = custom < 0 && (d.pad != 0 || d.lt || d.rt)
        val useKeys = (mode == GalvanConfig.MODE_KBM) || !hasPad
        val usePad = hasPad && (mode != GalvanConfig.MODE_KBM)
        if (useKeys) {
            if (vk > 0) key(vk, down)
            if (mouse >= 0) sink?.mouseButton(mouse, down)
        }
        if (usePad) {
            if (d.lt) lt = if (down) 255 else 0
            if (d.rt) rt = if (down) 255 else 0
            pad(d.pad, down)
        }
        if (down) {
            if (d.id == "PA") sink?.onConfirmMenuHook()
            else if (d.id == "PB") sink?.onBackMenuHook()
        }
    }

    private fun flush(i: Item) { i.pending?.let { removeCallbacks(it); it.run() } }

    private fun startPress(i: Item) {
        flush(i) // a quick second tap must first finish the previous one
        if (i.pressed++ == 0) {
            i.downAt = SystemClock.uptimeMillis()
            press(i, true)
        }
        if (haptics) performHapticFeedback(HapticFeedbackConstants.VIRTUAL_KEY)
    }

    private fun endPress(i: Item) {
        if (i.pressed <= 0) return
        if (--i.pressed > 0) return
        // hold at least 120 ms so a slow frame still sees a quick tap
        val wait = 120L - (SystemClock.uptimeMillis() - i.downAt)
        if (wait <= 0) { press(i, false); return }
        val r = Runnable { i.pending = null; press(i, false); invalidate() }
        i.pending = r
        postDelayed(r, wait)
    }

    private fun dpadDir(f: Finger, i: Item, dir: Int) {
        if (f.dir == dir) return
        val vks = intArrayOf(0x26, 0x28, 0x25, 0x27); val masks = intArrayOf(1, 2, 4, 8)
        fun send(d: Int, down: Boolean) {
            // Send both arrow keys and XInput D-pad so UE5 menus & gameplay always respond
            key(vks[d], down)
            pad(masks[d], down)
        }
        if (f.dir >= 0) send(f.dir, false)
        f.dir = dir
        if (dir >= 0) { sink?.onDpadMenuHook(); send(dir, true) }
    }

    private fun moveStick(f: Finger) {
        val max = stickRadius()
        val ox = if (fixedStick) stickHome().x else f.x0
        val oy = if (fixedStick) stickHome().y else f.y0
        var dx = f.x - ox; var dy = f.y - oy
        val dist = hypot(dx, dy)
        val reach = dist / max
        if (dist > max) { dx *= max / dist; dy *= max / dist }
        stickX = dx; stickY = dy
        if (reach < deadZone) { lx = 0; ly = 0 }
        else if (mode == GalvanConfig.MODE_KBM) {
            // clean 8-way: each axis is fully on or off
            val a = atan2(-dy, dx)
            lx = if (abs(cos(a)) > 0.38f) (if (cos(a) > 0) 32767 else -32767) else 0
            ly = if (abs(sin(a)) > 0.38f) (if (sin(a) > 0) 32767 else -32767) else 0
        } else {
            lx = (dx / max * 32767).toInt().coerceIn(-32767, 32767)
            ly = (-dy / max * 32767).toInt().coerceIn(-32767, 32767)
        }
        setSprint(autoRun && reach > 1.35f && ly > 0)
        sink?.sticks(lx, ly, rx, ry)
    }

    private fun setSprint(on: Boolean) {
        if (on == sprint) return
        sprint = on
        if (mode != GalvanConfig.MODE_PAD) key(0x10, on) else pad(0x40, on)
    }

    /** Gamepad camera: the right stick goes back to centre when the finger stops. */
    private val settle = object : Runnable {
        override fun run() {
            if (rx == 0 && ry == 0) return
            if (SystemClock.uptimeMillis() - lastLookAt > 50) { rx = 0; ry = 0; sink?.sticks(lx, ly, 0, 0) }
            else postDelayed(this, 16)
        }
    }

    private fun lookBy(dx: Float, dy: Float) {
        val c = context
        val dens = max(1f, resources.displayMetrics.density)
        // v11.7.0: Instant 1:1 raw touch-delta camera rotation (zero low-pass lag or heavy feel!)
        val sx = GalvanConfig.int(c, "sens_x", 120) / 100f
        val sy = GalvanConfig.int(c, "sens_y", 85) / 100f * if (GalvanConfig.bool(c, "invert_y", false)) -1f else 1f
        val ndx = (dx / dens).coerceIn(-140f, 140f)
        val ndy = (dy / dens).coerceIn(-80f, 80f)
        sink?.look(ndx * sx * 2.15f, ndy * sy * 1.45f)
    }

    // ---------------- touch ----------------
    override fun onTouchEvent(e: MotionEvent): Boolean {
        val idx = e.actionIndex
        val id = e.getPointerId(idx)
        when (e.actionMasked) {
            MotionEvent.ACTION_DOWN, MotionEvent.ACTION_POINTER_DOWN -> down(id, e.getX(idx), e.getY(idx))
            MotionEvent.ACTION_MOVE -> for (n in 0 until e.pointerCount) move(e.getPointerId(n), e.getX(n), e.getY(n))
            MotionEvent.ACTION_UP, MotionEvent.ACTION_POINTER_UP -> up(id, false)
            MotionEvent.ACTION_CANCEL -> releaseAll()
        }
        invalidate()
        return true
    }

    private fun down(id: Int, x: Float, y: Float) {
        val now = SystemClock.uptimeMillis()
        val i = hit(x, y)
        if (sink == null) {
            selected = i; onSelect?.invoke(i)
            fingers[id] = Finger(i, EDIT, x, y, now)
            return
        }
        if (i != null) {
            if (i.def.id == "MENU") { sink.menu(); return }
            if (i.def.id == "MOUSE") { pointer = !pointer; Sfx.play("toggle"); return }
            val f = Finger(i, BUTTON, x, y, now)
            fingers[id] = f
            if (i.def.kind == Kind.DPAD) { dpadDir(f, i, dirOf(i, x, y)); if (haptics) performHapticFeedback(HapticFeedbackConstants.VIRTUAL_KEY) }
            else startPress(i)
            return
        }
        if (pointer) {
            if (enterPill.contains(x, y)) {
                enterFlash = now
                Sfx.play("select")
                sink?.key(0x0D, true); sink?.onConfirmMenuHook()
                postDelayed({ sink?.key(0x0D, false); invalidate() }, 90)
                return
            }
            if (escPill.contains(x, y)) {
                escFlash = now
                Sfx.play("back")
                sink?.key(0x1B, true); sink?.onBackMenuHook()
                postDelayed({ sink?.key(0x1B, false); invalidate() }, 90)
                return
            }
            px = x.coerceIn(0f, width - 1f); py = y.coerceIn(0f, height - 1f)
            cursorX = px; cursorY = py; cursorAt = now
            sink?.touchMouse(0, px, py) // immediate WM_MOUSEMOVE + WM_LBUTTONDOWN on finger down
            fingers[id] = Finger(null, TRACK, px, py, now)
            return
        }
        val home = stickHome()
        val stickZone = if (fixedStick) hypot(x - home.x, y - home.y) < stickRadius() * 1.6f else x < width * 0.34f && y > height * 0.40f
        if (stickZone && !hideAll && fingers.values.none { it.role == STICK }) {
            val f = Finger(null, STICK, x, y, now)
            fingers[id] = f
            stickX = 0f; stickY = 0f
            if (fixedStick) moveStick(f)
        } else fingers[id] = Finger(null, LOOK, x, y, now)
    }

    private fun dirOf(i: Item, x: Float, y: Float): Int {
        val dx = x - i.cx; val dy = y - i.cy
        return if (abs(dy) > abs(dx)) { if (dy < 0) 0 else 1 } else { if (dx < 0) 2 else 3 }
    }

    private fun move(id: Int, x: Float, y: Float) {
        val f = fingers[id] ?: return
        val dx = x - f.x; val dy = y - f.y
        if (dx == 0f && dy == 0f) return
        f.x = x; f.y = y
        val slop = height * 0.004f
        val wasMoved = f.moved
        if (hypot(x - f.x0, y - f.y0) > slop) f.moved = true
        val i = f.item
        when (f.role) {
            EDIT -> if (i != null) {
                i.l.x = ((i.cx + dx) / width).coerceIn(0.02f, 0.98f)
                i.l.y = ((i.cy + dy) / height).coerceIn(0.04f, 0.96f)
                place()
            }
            STICK -> moveStick(f)
            LOOK -> if (f.moved) lookBy(dx, dy)
            TRACK -> {
                px = x.coerceIn(0f, width - 1f); py = y.coerceIn(0f, height - 1f)
                val t = SystemClock.uptimeMillis()
                if (t - lastHoverAt > 16) { lastHoverAt = t; sink?.touchMouse(2, px, py) }
            }
            BUTTON -> if (i != null) {
                if (i.def.kind == Kind.DPAD) dpadDir(f, i, dirOf(i, x, y))
                else if (i.def.look && f.moved) lookBy(dx, dy)
            }
        }
    }

    private fun up(id: Int, cancel: Boolean) {
        val f = fingers.remove(id) ?: return
        val i = f.item
        when (f.role) {
            EDIT -> if (i != null) GalvanConfig.saveLayout(context, i.def.id, i.l)
            STICK -> {
                lx = 0; ly = 0; stickX = 0f; stickY = 0f; setSprint(false); sink?.sticks(0, 0, rx, ry)
                if (!cancel && !f.moved && SystemClock.uptimeMillis() - f.t0 < 300) tap(f.x, f.y)
            }
            LOOK -> if (!cancel && !f.moved && SystemClock.uptimeMillis() - f.t0 < 450) tap(f.x, f.y)
            TRACK -> {
                val ux = f.x.coerceIn(0f, width - 1f); val uy = f.y.coerceIn(0f, height - 1f)
                px = ux; py = uy
                val heldMs = SystemClock.uptimeMillis() - f.t0
                val delay = if (heldMs < 65L) 65L - heldMs else 0L
                if (delay > 0L) postDelayed({ sink?.touchMouse(1, ux, uy) }, delay)
                else sink?.touchMouse(1, ux, uy)
                postDelayed({ invalidate() }, 450)
            }
            BUTTON -> if (i != null) { if (i.def.kind == Kind.DPAD) dpadDir(f, i, -1) else endPress(i) }
        }
    }

    private fun tap(x: Float, y: Float) {
        if (!tapClick) return
        cursorX = x; cursorY = y; cursorAt = SystemClock.uptimeMillis()
        sink?.click(x, y)
        if (showCursor) postDelayed({ invalidate() }, 1200)
    }

    fun releaseAll() {
        fingers.keys.toList().forEach { up(it, true) }
        items.forEach { flush(it) }
        setSprint(false)
    }

    // ---------------- drawing ----------------
    private fun argb(a: Float, color: Int) = Color.argb((a * 255).toInt().coerceIn(0, 255), Color.red(color), Color.green(color), Color.blue(color))

    /** Hexagon with softly rounded points (the shape of the default style). */
    private fun hex(cx: Float, cy: Float, r: Float) {
        path.reset()
        val pts = Array(6) { k -> val a = Math.toRadians(60.0 * k - 90); (cx + r * cos(a).toFloat()) to (cy + r * sin(a).toFloat()) }
        for (k in 0 until 6) {
            val c = pts[k]; val prev = pts[(k + 5) % 6]; val next = pts[(k + 1) % 6]
            val t = 0.18f
            val ax = c.first + (prev.first - c.first) * t; val ay = c.second + (prev.second - c.second) * t
            val bx = c.first + (next.first - c.first) * t; val by = c.second + (next.second - c.second) * t
            if (k == 0) path.moveTo(ax, ay) else path.lineTo(ax, ay)
            path.quadTo(c.first, c.second, bx, by)
        }
        path.close()
    }

    /** One button body: shadow glow, a lit gradient and a soft shine. No outlines. */
    private fun body(canvas: Canvas, cx: Float, cy: Float, r: Float, a: Float, col: Int, held: Boolean) {
        val round = style == 1
        fun shape(rr: Float) { if (round) { path.reset(); path.addCircle(cx, cy, rr, Path.Direction.CW) } else hex(cx, cy, rr) }
        p.style = Paint.Style.FILL
        if (style == 3) { if (held) { p.color = argb(0.45f, col); shape(r); canvas.drawPath(path, p) }; return }
        // glow behind the button
        p.color = Color.WHITE
        p.shader = RadialGradient(cx, cy, r * 1.3f, intArrayOf(argb(a * if (held) 0.9f else 0.35f, col), argb(0f, col)), floatArrayOf(0.6f, 1f), Shader.TileMode.CLAMP)
        canvas.drawCircle(cx, cy, r * 1.3f, p)
        val top: Int; val bottom: Int
        if (style == 2) { top = argb(a * 0.45f, Color.WHITE); bottom = argb(a * 0.18f, Color.WHITE) }
        else if (held) { top = argb(0.98f, Color.WHITE); bottom = argb(0.98f, col) }
        else { top = argb(min(1f, a * 1.05f), mix(col, Color.BLACK, 0.45f)); bottom = argb(a, mix(col, Color.BLACK, 0.84f)) }
        p.shader = LinearGradient(cx, cy - r, cx, cy + r, top, bottom, Shader.TileMode.CLAMP)
        shape(r); canvas.drawPath(path, p)
        // inner face, one step darker, gives depth
        if (!held && style != 2) {
            p.shader = RadialGradient(cx, cy - r * 0.25f, r * 1.05f, argb(a, mix(col, Color.BLACK, 0.62f)), argb(a, mix(col, Color.BLACK, 0.90f)), Shader.TileMode.CLAMP)
            shape(r * 0.84f); canvas.drawPath(path, p)
        }
        p.shader = LinearGradient(cx, cy - r, cx, cy, argb(a * 0.28f, Color.WHITE), argb(0f, Color.WHITE), Shader.TileMode.CLAMP)
        shape(r * 0.84f); canvas.drawPath(path, p)
        p.shader = null
    }

    private fun mix(a: Int, b: Int, t: Float) = Color.rgb(
        (Color.red(a) + (Color.red(b) - Color.red(a)) * t).toInt(),
        (Color.green(a) + (Color.green(b) - Color.green(a)) * t).toInt(),
        (Color.blue(a) + (Color.blue(b) - Color.blue(a)) * t).toInt())

    override fun onDraw(canvas: Canvas) {
        val editing = sink == null
        if (editing && gridOn) {
            p.style = Paint.Style.FILL; p.color = Color.parseColor("#14A8F232")
            val step = height / 10f
            var x = width / 2f % step
            while (x < width) { canvas.drawRect(x, 0f, x + 1.5f, height.toFloat(), p); x += step }
            var y = 0f
            while (y < height) { canvas.drawRect(0f, y, width.toFloat(), y + 1.5f, p); y += step }
        }
        if (!hideAll && !pointer) drawStick(canvas)
        for (i in items) {
            val system = i.def.id == "MENU" || i.def.id == "MOUSE"
            if (!editing && (!i.l.visible || ((hideAll || pointer) && !system))) continue
            if (editing && !i.l.visible && !showHidden && i !== selected) continue
            val a = if (editing && !i.l.visible) 0.25f else opacity
            if (editing && i === selected) {
                p.style = Paint.Style.FILL; p.color = Color.parseColor("#66FFFFFF")
                canvas.drawCircle(i.cx, i.cy, i.r * 1.35f, p)
            }
            if (i.def.kind == Kind.DPAD) drawDpad(canvas, i, a) else drawButton(canvas, i, a, i.pressed > 0 || (pointer && i.def.id == "MOUSE"))
        }
        if (pointer && sink != null) {
            val ph = height * 0.068f
            val pw = height * 0.165f
            val top = height * 0.028f
            val gap = height * 0.018f
            val rightEdge = width - height * 0.04f
            escPill.set(rightEdge - pw, top, rightEdge, top + ph)
            enterPill.set(escPill.left - gap - pw, top, escPill.left - gap, top + ph)
            val nowMs = SystemClock.uptimeMillis()
            fun drawPill(r: RectF, label: String, hot: Boolean, accent: Int) {
                p.style = Paint.Style.FILL
                p.color = if (hot) accent else Color.parseColor("#CC08180F")
                canvas.drawRoundRect(r, ph * 0.35f, ph * 0.35f, p)
                p.style = Paint.Style.STROKE; p.strokeWidth = 2.5f; p.color = accent
                canvas.drawRoundRect(r, ph * 0.35f, ph * 0.35f, p)
                p.style = Paint.Style.FILL; p.typeface = Ui.bold(context); p.textAlign = Paint.Align.CENTER
                p.textSize = ph * 0.44f; p.color = if (hot) Ui.INK else Color.WHITE
                canvas.drawText(label, r.centerX(), r.centerY() - (p.ascent() + p.descent()) / 2f, p)
            }
            drawPill(enterPill, "ENTER", nowMs - enterFlash < 160, Ui.LIME)
            drawPill(escPill, "ESC / BACK", nowMs - escFlash < 160, Color.parseColor("#FFFF6B6B"))
            if (cursorX >= 0 && nowMs - cursorAt < 450) {
                p.style = Paint.Style.STROKE; p.strokeWidth = 4f; p.color = argb(0.9f, Ui.LIME)
                canvas.drawCircle(cursorX, cursorY, height * 0.032f, p)
                p.style = Paint.Style.FILL; p.color = argb(0.28f, Ui.LIME)
                canvas.drawCircle(cursorX, cursorY, height * 0.032f, p)
            }
        } else if (showCursor && cursorX >= 0 && SystemClock.uptimeMillis() - cursorAt < 1000) {
            p.style = Paint.Style.FILL; p.color = argb(0.8f, Ui.LIME)
            canvas.drawCircle(cursorX, cursorY, 10f, p)
        }
    }

    private fun drawArrow(canvas: Canvas, x: Float, y: Float) {
        val s = height * 0.055f
        path.reset()
        path.moveTo(x, y); path.lineTo(x, y + s); path.lineTo(x + s * 0.27f, y + s * 0.74f)
        path.lineTo(x + s * 0.47f, y + s * 1.16f); path.lineTo(x + s * 0.64f, y + s * 1.08f)
        path.lineTo(x + s * 0.45f, y + s * 0.68f); path.lineTo(x + s * 0.80f, y + s * 0.66f); path.close()
        p.style = Paint.Style.FILL; p.color = Color.WHITE
        p.setShadowLayer(8f, 2f, 3f, Color.BLACK); canvas.drawPath(path, p); p.clearShadowLayer()
    }

    private fun drawStick(canvas: Canvas) {
        val f = fingers.values.firstOrNull { it.role == STICK }
        val home = stickHome()
        val ox = if (fixedStick || f == null) home.x else f.x0
        val oy = if (fixedStick || f == null) home.y else f.y0
        val r = stickRadius()
        val a = if (f == null) opacity * 0.75f else opacity
        val round = style == 1
        p.style = Paint.Style.FILL; p.color = Color.WHITE
        p.shader = RadialGradient(ox, oy, r * 1.05f, intArrayOf(argb(a * 0.20f, Color.BLACK), argb(a * 0.55f, Color.BLACK), argb(a * 0.55f, Ui.LIME), argb(0f, Ui.LIME)),
            floatArrayOf(0f, 0.80f, 0.92f, 1f), Shader.TileMode.CLAMP)
        canvas.drawCircle(ox, oy, r * 1.05f, p)
        p.shader = null
        // four small direction dots
        p.color = argb(a * 0.8f, Color.WHITE)
        for (k in 0 until 4) {
            val an = Math.toRadians(90.0 * k)
            canvas.drawCircle(ox + r * 0.70f * cos(an).toFloat(), oy + r * 0.70f * sin(an).toFloat(), r * 0.035f, p)
        }
        val kx = ox + if (f == null) 0f else stickX
        val ky = oy + if (f == null) 0f else stickY
        val kr = r * 0.44f
        val col = if (sprint) Color.WHITE else Ui.LIME
        p.color = Color.WHITE
        p.shader = LinearGradient(kx, ky - kr, kx, ky + kr, argb(a, mix(col, Color.WHITE, 0.25f)), argb(a, mix(col, Color.BLACK, 0.55f)), Shader.TileMode.CLAMP)
        if (round) canvas.drawCircle(kx, ky, kr, p) else { hex(kx, ky, kr); canvas.drawPath(path, p) }
        p.shader = RadialGradient(kx, ky, kr * 0.62f, argb(a, mix(col, Color.BLACK, 0.80f)), argb(a, mix(col, Color.BLACK, 0.55f)), Shader.TileMode.CLAMP)
        if (round) canvas.drawCircle(kx, ky, kr * 0.62f, p) else { hex(kx, ky, kr * 0.62f); canvas.drawPath(path, p) }
        p.shader = null
    }

    private fun drawButton(canvas: Canvas, i: Item, a: Float, held: Boolean) {
        val r = i.r * if (held) 0.94f else 1f
        val col = if (i.def.accent == 0xFFF4FBF0.toInt()) Ui.LIME else i.def.accent
        body(canvas, i.cx, i.cy, r * 1.04f, a, col, held)
        val fg = if (held) Ui.INK else argb(min(1f, a + 0.3f), Color.WHITE)
        val custom = i.l.key >= 0
        val name = if (custom) GalvanConfig.keyChoices.firstOrNull { it.second == i.l.key }?.first ?: i.def.label else i.def.label
        val icon = if (custom || i.def.icon.isEmpty()) null else icons.getOrPut(i.def.icon) { Ui.icon(context, i.def.icon) }
        p.style = Paint.Style.FILL; p.typeface = Ui.bold(context); p.textAlign = Paint.Align.CENTER; p.color = fg
        if (icon != null) {
            Ui.drawIcon(canvas, icon, i.cx, i.cy, r * 1.02f, fg)
            // the name sits under the button, so the icon stays large and clear
            if (i.def.id != "MENU" && r > height * 0.045f) {
                p.color = argb(min(1f, a + 0.25f), Color.WHITE); p.textSize = height * 0.027f
                p.setShadowLayer(5f, 0f, 1f, Color.BLACK)
                canvas.drawText(name, i.cx, i.cy + r * 1.04f + height * 0.022f, p)
                p.clearShadowLayer()
            }
        } else {
            p.textSize = r * if (name.length <= 2) 0.85f else 0.48f
            canvas.drawText(name, i.cx, i.cy - (p.ascent() + p.descent()) / 2, p)
        }
    }

    private fun drawDpad(canvas: Canvas, i: Item, a: Float) {
        val r = i.r; val w = r * 0.34f
        val dir = fingers.values.firstOrNull { it.item === i }?.dir ?: -1
        for ((d, rot) in listOf(0 to 0f, 3 to 90f, 1 to 180f, 2 to 270f)) {
            canvas.save(); canvas.rotate(rot, i.cx, i.cy)
            path.reset()
            path.moveTo(i.cx - w, i.cy - r); path.lineTo(i.cx + w, i.cy - r); path.lineTo(i.cx + w, i.cy - r * 0.45f)
            path.lineTo(i.cx, i.cy - r * 0.14f); path.lineTo(i.cx - w, i.cy - r * 0.45f); path.close()
            p.style = Paint.Style.FILL; p.color = if (dir == d) argb(0.95f, Ui.LIME) else argb(a * 0.82f, Color.parseColor("#0E2617"))
            canvas.drawPath(path, p)
            canvas.restore()
        }
    }
}
