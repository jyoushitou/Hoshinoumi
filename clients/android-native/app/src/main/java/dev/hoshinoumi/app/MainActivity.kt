package dev.hoshinoumi.app

import android.os.Bundle
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.activity.enableEdgeToEdge
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.material3.Surface
import androidx.compose.ui.Modifier
import dev.hoshinoumi.app.ui.nav.NaoApp
import dev.hoshinoumi.app.ui.theme.Nao
import dev.hoshinoumi.app.ui.theme.NaoTheme

class MainActivity : ComponentActivity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        enableEdgeToEdge()
        setContent {
            NaoTheme {
                Surface(modifier = Modifier.fillMaxSize(), color = Nao.Bg) {
                    NaoApp()
                }
            }
        }
    }
}
