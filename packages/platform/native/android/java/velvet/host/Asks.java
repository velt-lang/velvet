// velvet/platform (internal), Android: what our C asks of the system (system.c). On the first thread, but for `folder`.
package velvet.host;

import android.app.UiModeManager;
import android.content.ClipData;
import android.content.ClipboardManager;
import android.content.Context;
import android.content.Intent;
import android.content.res.Configuration;
import android.net.Uri;
import android.os.Build;
import android.provider.Settings;

@SuppressWarnings("unused") // (C calls them by name)
final class Asks {
  private Asks() {}

  static Context app; // the process's: it outlives each activity

  // Where the app keeps its settings: nobody else can read it, and it goes with the app.
  static String folder() {
    return app.getFilesDir().getPath();
  }

  // Bit 32: less motion, 33: dark, 34: more contrast; below them the user's colour as 0xRRGGBB, or all ones: none.
  static long wishes() {
    float speed = Settings.Global.getFloat(app.getContentResolver(), Settings.Global.ANIMATOR_DURATION_SCALE, 1);
    int night = app.getResources().getConfiguration().uiMode & Configuration.UI_MODE_NIGHT_MASK;
    long colour = Build.VERSION.SDK_INT >= 31 ? app.getColor(android.R.color.system_accent1_500) & 0xFFFFFF : 0xFFFFFFFFL;
    boolean contrast = Build.VERSION.SDK_INT >= 34 && app.getSystemService(UiModeManager.class).getContrast() > 0;
    return (speed == 0 ? 1L << 32 : 0) | (contrast ? 1L << 34 : 0) | (night == Configuration.UI_MODE_NIGHT_YES ? 1L << 33 : 0) | colour;
  }

  // How many times larger than usual the user wants text. (From Android 14 on it is the factor for running text alone: larger text
  // grows less there, which is the program's matter.)
  static float textScale() {
    return app.getResources().getConfiguration().fontScale;
  }

  static boolean open(String url) {
    try {
      app.startActivity(new Intent(Intent.ACTION_VIEW, Uri.parse(url)).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK));
      return true;
    } catch (RuntimeException e) { // (nobody opens it, or it may not go out; what Java says of it has the address in it)
      return false;
    }
  }

  static void copy(String text) {
    app.getSystemService(ClipboardManager.class).setPrimaryClip(ClipData.newPlainText("", text));
  }

  // null: there is no text. (Android gives it only to the app in front, and shows the user that it did.)
  static String paste() {
    ClipboardManager all = app.getSystemService(ClipboardManager.class);
    ClipData clip = all.hasPrimaryClip() ? all.getPrimaryClip() : null;
    if (clip == null || clip.getItemCount() == 0) return null;
    CharSequence text = clip.getItemAt(0).coerceToText(app);
    return text == null ? null : text.toString();
  }
}
