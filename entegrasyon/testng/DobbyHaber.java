package dobby;

import org.testng.IConfigurationListener;
import org.testng.IExecutionListener;
import org.testng.ITestListener;
import org.testng.ITestResult;

import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.util.concurrent.atomic.AtomicBoolean;

/**
 * Koşu bitince Dobby'ye haber verir: hepsi geçtiyse zıplayıp sevinir, biri bile kaldıysa pati atar.
 * Cucumber senaryoları TestNG üzerinden koştuğu için (AbstractTestNGCucumberTests) onlar da sayılır.
 * Dobby yalnızca bu bilgisayardaki küçük bir dosyayı okur; hiçbir şey internete gitmez.
 */
public class DobbyHaber implements IExecutionListener, ITestListener, IConfigurationListener {

    private static final AtomicBoolean KALDI = new AtomicBoolean();

    @Override
    public void onTestFailure(ITestResult sonuc) {
        KALDI.set(true);
    }

    @Override
    public void onConfigurationFailure(ITestResult sonuc) {
        KALDI.set(true);
    }

    @Override
    public void onExecutionFinish() {
        yaz(KALDI.get() ? "kaldi" : "gecti");
    }

    static Path haberDosyasi() {
        String sistem = System.getProperty("os.name").toLowerCase();
        String ev = System.getProperty("user.home");
        if (sistem.startsWith("windows")) {
            return Paths.get(System.getenv("APPDATA"), "Dobby", "haber");
        }
        if (sistem.startsWith("mac")) {
            return Paths.get(ev, "Library", "Application Support", "Dobby", "haber");
        }
        String ayar = System.getenv("XDG_CONFIG_HOME");
        return Paths.get(ayar == null || ayar.isEmpty() ? ev + "/.config" : ayar, "dobby", "haber");
    }

    private static void yaz(String haber) {
        try {
            Path dosya = haberDosyasi();
            Files.createDirectories(dosya.getParent());
            Files.write(dosya, haber.getBytes(StandardCharsets.UTF_8));
        } catch (IOException | RuntimeException e) {
            System.err.println("Dobby'ye haber verilemedi: " + e);   // testlerin sonucunu etkilemez
        }
    }
}
