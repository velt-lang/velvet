// velvet/platform (internal), Android: when the app's sound rests (sound.c). The system gives the sound to one app at a time: it is
// asked for only while the app has an output, so that one that plays nothing never stops the person's music. On the first thread.
package velvet.host;

import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;
import android.content.IntentFilter;
import android.media.AudioAttributes;
import android.media.AudioFocusRequest;
import android.media.AudioManager;
import android.os.Build;

final class Sound {
  private Sound() {}

  // The reasons of a rest (VSND_REST_… in sound.h); several can hold at once.
  private static final int BEHIND = 1, OTHER = 2, LOUD = 4;

  private static boolean wanted; // the app has an output
  private static boolean ours; // the system gave us the sound, or will say when (a call that goes on)
  private static boolean behind;
  private static AudioFocusRequest request;

  // Another app took the sound, or gives it back.
  private static final AudioManager.OnAudioFocusChangeListener heard = change -> {
    if (change == AudioManager.AUDIOFOCUS_GAIN) {
      Native.soundRest(OTHER, false);
    } else if (change == AudioManager.AUDIOFOCUS_LOSS_TRANSIENT) {
      Native.soundRest(OTHER, true);
    } else if (change == AudioManager.AUDIOFOCUS_LOSS) {
      // For good: the system says nothing more, and the sound is asked for anew when the person is back at the app.
      Native.soundRest(OTHER, true);
      ours = false;
    }
    // (Quieter for a moment, as for a spoken direction, is the system's own doing.)
  };

  // Headphones are about to go, and the loudspeaker would be next.
  private static final BroadcastReceiver noisy = new BroadcastReceiver() {
    @Override
    public void onReceive(Context c, Intent i) {
      Native.soundRest(LOUD, true);
    }
  };

  private static AudioManager audio() {
    return Asks.app.getSystemService(AudioManager.class);
  }

  // After a turn that the app's sound asked for, and once as the app begins.
  static void look() {
    boolean now = Native.soundWanted();
    if (now == wanted) return;
    wanted = now;
    if (now) {
      IntentFilter f = new IntentFilter(AudioManager.ACTION_AUDIO_BECOMING_NOISY);
      if (Build.VERSION.SDK_INT >= 33) Asks.app.registerReceiver(noisy, f, Context.RECEIVER_NOT_EXPORTED);
      else Asks.app.registerReceiver(noisy, f);
      if (!behind) ask();
    } else {
      Asks.app.unregisterReceiver(noisy);
      giveBack();
      Native.soundRest(OTHER | LOUD, false);
    }
  }

  // Refused, as during a call that doesn't let us wait: it rests, and is asked again when the person is back.
  private static void ask() {
    if (ours) return;
    if (request == null) {
      AudioAttributes what = new AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_GAME)
          .setContentType(AudioAttributes.CONTENT_TYPE_SONIFICATION).build();
      request = new AudioFocusRequest.Builder(AudioManager.AUDIOFOCUS_GAIN).setAudioAttributes(what)
          .setAcceptsDelayedFocusGain(true).setOnAudioFocusChangeListener(heard).build();
    }
    int answer = audio().requestAudioFocus(request);
    ours = answer != AudioManager.AUDIOFOCUS_REQUEST_FAILED;
    Native.soundRest(OTHER, answer != AudioManager.AUDIOFOCUS_REQUEST_GRANTED);
  }

  private static void giveBack() {
    if (ours) audio().abandonAudioFocusRequest(request);
    ours = false;
  }

  // The person is at the app again: a finger on it, or it came to the front. What headphones pulled out silenced sounds again.
  static void back() {
    if (!wanted) return;
    Native.soundRest(LOUD, false);
    ask();
  }

  // Behind another app it rests, and gives the sound back to the system: what the person listened to before may go on. Seen again,
  // it asks anew.
  static void front(int how) {
    behind = how == Native.FRONT_BEHIND;
    Native.soundRest(BEHIND, behind);
    if (behind) giveBack();
    else if (how == Native.FRONT_INPUT) back();
    else if (wanted) ask();
  }
}
