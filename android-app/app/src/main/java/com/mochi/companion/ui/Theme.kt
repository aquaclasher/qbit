package com.mochi.companion.ui

import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.darkColorScheme
import androidx.compose.runtime.Composable
import androidx.compose.ui.graphics.Color

val MochiBg = Color(0xFF090D16)
val MochiSurface = Color(0xFF0E1525)
val MochiCard = Color(0xFF131C2F)
val MochiCardAlt = Color(0xFF1B2741)
val MochiBorder = Color(0xFF263554)
val MochiCyan = Color(0xFF38BDF8)
val MochiViolet = Color(0xFFA855F7)
val MochiGreen = Color(0xFF34D399)
val MochiAmber = Color(0xFFFBBF24)
val MochiRed = Color(0xFFF87171)
val MochiText = Color(0xFFF1F5F9)
val MochiMuted = Color(0xFF94A3B8)

private val MochiColorScheme = darkColorScheme(
    primary = MochiCyan,
    onPrimary = Color(0xFF04131D),
    secondary = MochiViolet,
    onSecondary = Color.White,
    background = MochiBg,
    onBackground = MochiText,
    surface = MochiSurface,
    onSurface = MochiText,
    surfaceVariant = MochiCard,
    onSurfaceVariant = MochiMuted,
    outline = MochiBorder,
    error = MochiRed
)

@Composable
fun MochiTheme(content: @Composable () -> Unit) {
    MaterialTheme(
        colorScheme = MochiColorScheme,
        content = content
    )
}
