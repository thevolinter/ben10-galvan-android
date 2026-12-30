package com.volvision.galvan.recomp

import android.content.Context
import android.graphics.Bitmap
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.Paint
import android.view.View
import android.view.animation.DecelerateInterpolator
import android.widget.FrameLayout
import android.widget.LinearLayout

/** Still background: the user's picture, whole and unmoving. */
class ArtView(c: Context, private val shade: Int, name: String = "hero") : View(c) {
    private val art: Bitmap? = Ui.art(c, name)
    private val p = Paint(Paint.FILTER_BITMAP_FLAG)
    override fun onDraw(canvas: Canvas) {
        art?.let { Ui.fullArt(canvas, it, width.toFloat(), height.toFloat(), p) }
        if (shade != 0) canvas.drawColor(shade)
    }
}

/** Pages on top of the home screen. A page slides in from the side it was opened from and slides back out. */
class Nav(c: Context, private val host: FrameLayout) {
    class Page(val title: String, val build: (LinearLayout) -> Unit)

    /** Each section has its own picture behind it. */
    private fun pictureFor(title: String) = when (title) {
        "Graphics" -> "alienx"; "Controls" -> "fourarms"; "Sound" -> "shock"; "Game files" -> "cannonbolt"
        "Updates" -> "omni"; "About" -> "holo"; else -> null
    }
    private class Entry(val page: Page, val view: View, val fromLeft: Boolean)
    private val context = c
    private val stack = ArrayList<Entry>()
    var onRootShown: (() -> Unit)? = null
    var onRootCovered: (() -> Unit)? = null
    var onBackIntercept: (() -> Boolean)? = null

    val depth get() = stack.size

    private fun make(page: Page): View {
        val c = context
        val root = FrameLayout(c)
        val section = stack.firstOrNull()?.page?.title ?: page.title
        root.addView(ArtView(c, Color.parseColor("#D907130B"), pictureFor(section) ?: "hero"), FrameLayout.LayoutParams(-1, -1))
        val col = LinearLayout(c).apply { orientation = LinearLayout.VERTICAL; setPadding(Ui.dpi(c, 36f), Ui.dpi(c, 14f), Ui.dpi(c, 36f), Ui.dpi(c, 14f)) }
        val head = LinearLayout(c).apply { gravity = android.view.Gravity.CENTER_VERTICAL }
        head.addView(Tile(c, "back", "BACK", sound = "back") { if (onBackIntercept?.invoke() != true) pop() }, LinearLayout.LayoutParams(Ui.dpi(c, 120f), Ui.dpi(c, 42f)))
        val trail = stack.joinToString("") { it.page.title + "  /  " }
        head.addView(Ui.text(c, trail, 16f, Ui.SUB).apply { setPadding(Ui.dpi(c, 20f), 0, 0, 0) })
        head.addView(Ui.text(c, page.title, 26f, Ui.TEXT, Ui.bold(c)))
        col.addView(head, LinearLayout.LayoutParams(-1, -2))
        val body = LinearLayout(c).apply { orientation = LinearLayout.VERTICAL; setPadding(0, Ui.dpi(c, 10f), 0, 0) }
        page.build(body)
        col.addView(body, LinearLayout.LayoutParams(-1, 0, 1f))
        root.addView(col, FrameLayout.LayoutParams(-1, -1))
        root.isClickable = true
        return root
    }

    private fun slide(v: View, to: Float, end: (() -> Unit)? = null) {
        v.animate().translationX(to).setDuration(240).setInterpolator(DecelerateInterpolator(1.8f))
            .withEndAction { end?.invoke() }.start()
    }

    fun push(page: Page, fromLeft: Boolean = stack.lastOrNull()?.fromLeft ?: false) {
        val below = stack.lastOrNull()?.view
        below?.animate()?.cancel()
        val v = make(page)
        stack.add(Entry(page, v, fromLeft))
        host.addView(v, FrameLayout.LayoutParams(-1, -1))
        val w = host.width.toFloat().takeIf { it > 0 } ?: context.resources.displayMetrics.widthPixels.toFloat()
        v.translationX = if (fromLeft) -w else w
        slide(v, 0f) {
            if (stack.lastOrNull()?.view === v) {
                below?.visibility = View.INVISIBLE
                onRootCovered?.invoke()
            }
        }
    }

    fun pop(): Boolean {
        val top = stack.removeLastOrNull() ?: return false
        top.view.animate().cancel()
        val w = host.width.toFloat().takeIf { it > 0 } ?: context.resources.displayMetrics.widthPixels.toFloat()
        val below = stack.lastOrNull()
        if (below != null) {
            below.view.animate().cancel()
            // rebuild so the values shown on the parent page are current
            stack.removeAt(stack.size - 1)
            val fresh = make(below.page)
            fresh.visibility = View.VISIBLE
            fresh.translationX = 0f
            stack.add(Entry(below.page, fresh, below.fromLeft))
            host.removeView(below.view)
            val idx = host.indexOfChild(top.view).let { if (it >= 0) it else host.childCount }
            host.addView(fresh, idx, FrameLayout.LayoutParams(-1, -1))
        } else onRootShown?.invoke()
        slide(top.view, if (top.fromLeft) -w else w) { host.removeView(top.view) }
        return true
    }

    /** Draws the current page again, without any animation. */
    fun refresh() {
        val top = stack.removeLastOrNull() ?: return
        top.view.animate().cancel()
        val n = make(top.page)
        n.visibility = View.VISIBLE
        n.translationX = 0f
        stack.add(Entry(top.page, n, top.fromLeft))
        val at = host.indexOfChild(top.view)
        host.removeView(top.view)
        val safeAt = if (at in 0..host.childCount) at else host.childCount
        host.addView(n, safeAt, FrameLayout.LayoutParams(-1, -1))
    }
}
