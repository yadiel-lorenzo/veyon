package io.github.yadiellorenzo.veyonteacher;
import java.io.*; import java.util.*;
/** Two teachers who show the student toolbar, the second one comes when the file "second" exists: user, password, port */
public class T {
  static void log(String s) { System.out.println(s); System.out.flush(); }
  static void await(String name) throws Exception { while (!new File(name).exists()) Thread.sleep(100); }
  static Client teacher(final String name, String[] a) throws Exception {
    final Client c = new Client("127.0.0.1", Integer.parseInt(a[2]), Login.withPassword(a[0], a[1]), 500, 1500, new Client.Listener() {
      public void onConnected(Client c) { log(name + " connected"); } public void onScreen(Client c) { }
      public void onMessage(Client c, UUID f, int m, Map<String, Object> x) { if (f.equals(Features.TOOLBAR)) { log(name + " toolbar " + c.send(Features.TOOLBAR, Features.TOOLBAR_SET_INFO, Features.arguments(true, name, "237", "237-01"))); c.send(Features.WEB_CONTROL, 0, Features.arguments(1, Features.websites("example.com wikipedia.org"))); } }
      public void onClosed(Client c, boolean d, String x) { log(name + " closed " + d + " " + x); } });
    c.start(); return c;
  }
  public static void main(String[] a) throws Exception {
    Client one = teacher("Master", a); await("second"); Client two = teacher("App", a); await("leave"); two.close(); await("quit"); one.close(); Thread.sleep(1000); System.exit(0);
  }
}
