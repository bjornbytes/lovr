package @ANDROID_PACKAGE@;

import android.app.NativeActivity;
import android.content.pm.PackageManager;

public class Activity extends NativeActivity {
  static {
    System.loadLibrary("openxr_loader");
    System.loadLibrary("lovr");
  }

  protected native void lovrPermissionEvent(int permission, boolean granted);

  @Override
  public void onRequestPermissionsResult(int requestCode, String[] permissions, int[] grantResults) {
    if (permissions.length == 0) return;

    int permission;
    switch (permissions[0]) {
      case "android.permission.RECORD_AUDIO": permission = 0; break;
      case "org.khronos.openxr.permission.ACCESS_DETAILED_HAND_DATA": permission = 1; break;
      case "android.permission.EYE_TRACKING_FINE": permission = 2; break;
      case "android.permission.BODY_TRACKING": permission = 3; break;
      case "android.permission.SCENE_UNDERSTANDING_COARSE": permission = 4; break;
      default: return;
    }

    lovrPermissionEvent(permission, grantResults[0] == PackageManager.PERMISSION_GRANTED);
  }
}
