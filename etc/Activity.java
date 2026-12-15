package @ANDROID_PACKAGE@;
import android.app.NativeActivity;
public class Activity extends NativeActivity {
  @Override public native void onRequestPermissionsResult(int requestCode, String[] permissions, int[] results);
}
