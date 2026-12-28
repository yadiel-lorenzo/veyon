package io.github.yadiellorenzo.veyonteacher;
import java.io.*; import java.util.*;
/** A teacher who shows the student toolbar and starts an exam when the files "exam", "end" and "quit" exist: user, password, port */
public class T {
  static void log(String s) { System.out.println(s); System.out.flush(); }
  static void await(String name) throws Exception { while (!new File(name).exists()) Thread.sleep(100); }
  public static void main(String[] a) throws Exception {
    final boolean[] shown = {false};
    final Client c = new Client("127.0.0.1", Integer.parseInt(a[2]), Login.withPassword(a[0], a[1]), 500, 1500, new Client.Listener() {
      public void onConnected(Client c) { log("APP connected"); } public void onScreen(Client c) { if (!shown[0]) { shown[0] = true; log("APP picture"); } }
      public void onMessage(Client c, UUID f, int m, Map<String, Object> x) { if (f.equals(Features.TOOLBAR)) log("APP hello, sent " + c.send(Features.TOOLBAR, Features.TOOLBAR_SET_INFO, Features.arguments(true, "Test Teacher", "237", "237-01"))); if (f.equals(Features.EXAM)) log("APP exam message " + m); }
      public void onClosed(Client c, boolean d, String x) { log("APP closed " + d + " " + x); } });
    c.start();
    await("exam"); log("APP exam " + c.send(Features.EXAM, Features.EXAM_START, Features.arguments("https://example.com", 1)));
    await("end"); log("APP end " + c.send(Features.EXAM, Features.EXAM_END, Features.NO_ARGUMENTS));
    await("quit"); c.close(); Thread.sleep(1000); System.exit(0);
  }
}
