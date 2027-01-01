// platform (tests), Android: another app that takes the sound from the one in front, as a call or a player does: a window one sees through,
// over the app, since the system gives the sound to no service any more. The app under it is still seen and only lost its input.
// am start -n velvet.keyboard/.Takes --ei how 1|2 (1: for good, 2: for a while); the same with --ei how 0 gives it back and goes.
// The log has whether the system gave it: "takes: true".
package velvet.keyboard;

import android.app.Activity;
import android.content.Intent;
import android.media.AudioFocusRequest;
import android.media.AudioManager;
import android.os.Bundle;
import android.util.Log;

public class Takes extends Activity {
  private AudioFocusRequest sound;

  @Override
  protected void onCreate(Bundle kept) {
    super.onCreate(kept);
    does(getIntent());
  }

  @Override
  protected void onNewIntent(Intent i) {
    super.onNewIntent(i);
    does(i);
  }

  private void does(Intent i) {
    AudioManager all = getSystemService(AudioManager.class);
    int how = i.getIntExtra("how", 0);
    if (how == 0) {
      if (sound != null) all.abandonAudioFocusRequest(sound);
      sound = null;
      Log.i("velvet", "takes: given back");
      finish();
      return;
    }
    sound = new AudioFocusRequest.Builder(how).setOnAudioFocusChangeListener(change -> {}).build();
    Log.i("velvet", "takes: " + (all.requestAudioFocus(sound) == AudioManager.AUDIOFOCUS_REQUEST_GRANTED));
  }
}
