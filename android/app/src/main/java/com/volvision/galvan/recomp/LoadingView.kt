package com.volvision.galvan.recomp

import android.content.Context
import android.graphics.*
import android.os.SystemClock
import android.view.MotionEvent
import android.view.View
import kotlin.math.*

/** Clean fullscreen loading screen that stays over the game until the selected mode actually enters gameplay. */
class LoadingView(c: Context, private val modeLabel: String, private val onSkip: () -> Unit) : View(c) {
    private val art = Ui.art(c, listOf("fourarms", "wildmutt", "cannonbolt", "shock", "alienx", "hero").random())
    private val logo = Ui.mark(c)
    private val logoRect = RectF()
    private val logoPaint = Paint(Paint.ANTI_ALIAS_FLAG or Paint.FILTER_BITMAP_FLAG).apply { alpha = 225 }
    private val start = SystemClock.uptimeMillis()
    private var shown = 1f
    private var dismissing = false
    private val p = Paint(Paint.ANTI_ALIAS_FLAG or Paint.FILTER_BITMAP_FLAG)
    private val path = Path()
    private val skipRect = RectF()

    @Volatile var targetPercent = 1f
    @Volatile var ready = false
    @Volatile var canSkip = false

    private val tick = object : Runnable {
        override fun run() { invalidate(); if (!dismissing) postDelayed(this, 120) }
    }

    override fun onAttachedToWindow() { super.onAttachedToWindow(); post(tick) }
    override fun onDetachedFromWindow() { removeCallbacks(tick); super.onDetachedFromWindow() }

    fun markCompleteAndDismiss(end: () -> Unit) {
        if (dismissing) return
        dismissing = true
        ready = true
        shown = 100f
        invalidate()
        Sfx.play("ready")
        // Hold at 100% ("Ready") for 1 full second before fading into gameplay
        postDelayed({
            animate().alpha(0f).setDuration(320).withEndAction(end).start()
        }, 1000L)
    }

    fun dismiss(end: () -> Unit) = markCompleteAndDismiss(end)

    override fun onDraw(canvas: Canvas) {
        val w = width.toFloat(); val h = height.toFloat()
        if (w == 0f) return
        art?.let { Ui.fullArt(canvas, it, w, h, p) }
        p.color = Color.WHITE
        p.shader = LinearGradient(0f, h * 0.55f, 0f, h, Color.TRANSPARENT, Color.parseColor("#FA050D08"), Shader.TileMode.CLAMP)
        canvas.drawRect(0f, h * 0.55f, w, h, p); p.shader = null

        val goal = if (ready) 100f else targetPercent.coerceIn(1f, 99f)
        if (goal > shown) {
            shown += max(0.18f, (goal - shown) * 0.14f)
            if (shown > goal) shown = goal
        }
        val pctInt = if (ready) 100 else shown.roundToInt().coerceIn(1, 99)

        val left = w * 0.06f; val right = w * 0.94f; val barY = h * 0.885f; val bh = h * 0.016f
        p.textAlign = Paint.Align.LEFT; p.typeface = Ui.bold(context); p.color = Ui.TEXT; p.textSize = h * 0.062f
        val label = if (ready) "Ready" else modeLabel
        canvas.drawText(label, left, barY - h * 0.03f, p)
        p.textAlign = Paint.Align.RIGHT; p.color = Ui.LIME; p.textSize = h * 0.085f
        canvas.drawText("$pctInt%", right, barY - h * 0.025f, p)
        p.color = Color.parseColor("#55FFFFFF"); canvas.drawRect(left, barY, right, barY + bh, p)
        p.color = Ui.LIME; canvas.drawRect(left, barY, left + (right - left) * pctInt / 100f, barY + bh, p)
        val secs = (SystemClock.uptimeMillis() - start) / 1000
        p.typeface = Ui.medium(context); p.textSize = h * 0.036f; p.color = Ui.SUB
        canvas.drawText("%d:%02d".format(secs / 60, secs % 60), right, barY + bh + h * 0.052f, p)
        p.textAlign = Paint.Align.LEFT

        val logoSz = h * 0.082f
        val titleX = if (logo != null) {
            val topY = h * 0.048f
            logoRect.set(left, topY, left + logoSz, topY + logoSz)
            canvas.drawBitmap(logo, null, logoRect, logoPaint)
            left + logoSz + h * 0.018f
        } else left
        p.typeface = Ui.bold(context); p.color = Ui.TEXT; p.textSize = h * 0.07f
        p.setShadowLayer(8f, 0f, 2f, Color.BLACK)
        canvas.drawText("BEN 10 GALVAN", titleX, h * 0.11f, p)
        p.textSize = h * 0.035f; p.color = Ui.LIME
        canvas.drawText("ANDROID ARM64 PORT", titleX, h * 0.16f, p)
        p.clearShadowLayer()

    }

    override fun onTouchEvent(e: MotionEvent): Boolean = true
}
