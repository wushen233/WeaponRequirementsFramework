import com.jpexs.decompiler.flash.SWF;
import com.jpexs.decompiler.flash.tags.Tag;
import java.io.*;
class LinkCard {
    static SWF open(String path) throws IOException, InterruptedException {
        try (var input = new FileInputStream(path)) { return new SWF(input, false); }
    }
    public static void main(String[] args) throws Exception {
        var tabs = open(args[0]);
        var row = open(args[1]);
        if (row.getAbcList().size() != 1) throw new IOException("Expected one row ABC");
        var abc = (Tag) row.getAbcList().get(0);
        abc.setSwf(tabs);
        if (tabs.getAbcList().size() != 2) throw new IOException("Expected CSF and Fusion HUD ABCs");
        int slot = tabs.getTags().indexOf((Tag) tabs.getAbcList().get(0));
        tabs.removeTag(slot);
        tabs.addTag(slot, abc);
        try (var stream = new FileOutputStream(args[2])) { tabs.saveTo(stream); }
    }
}
