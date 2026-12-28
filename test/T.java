package io.github.yadiellorenzo.veyonteacher;
import java.io.*; import java.util.*;
/** A teacher who shows the student toolbar, approves websites and starts an exam when the files "free", "exam", "end" and "quit" exist: user, password, port */
public class T {
  static void log(String s) { System.out.println(s); System.out.flush(); }
  static void await(String name) throws Exception { while (!new File(name).exists()) Thread.sleep(100); }
  public static void main(String[] a) throws Exception {
    final Client c = new Client("127.0.0.1", Integer.parseInt(a[2]), Login.withPassword(a[0], a[1]), 500, 1500, new Client.Listener() {
      public void onConnected(Client c) { log("APP connected"); } public void onScreen(Client c) { }
      public void onMessage(Client c, UUID f, int m, Map<String, Object> x) { if (f.equals(Features.TOOLBAR)) { c.send(Features.TOOLBAR, Features.TOOLBAR_SET_INFO, Features.arguments(true, "Test Teacher", "237", "237-01")); log("APP approved " + c.send(Features.WEB_CONTROL, 0, Features.arguments(1, Features.websites("example.com wikipedia.org")))); } }
      public void onClosed(Client c, boolean d, String x) { log("APP closed " + d + " " + x); } });
    c.start();
    await("free"); c.send(Features.WEB_CONTROL, 0, Features.arguments(0, new Wire.Strings()));
    await("exam"); log("APP exam " + c.send(Features.EXAM, Features.EXAM_START, Features.arguments("https://example.com", 1)));
    await("end"); log("APP end " + c.send(Features.EXAM, Features.EXAM_END, Features.NO_ARGUMENTS));
    await("quit"); c.close(); Thread.sleep(1000); System.exit(0);
  }
}
