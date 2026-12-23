using System;
using System.Text.RegularExpressions;

// Order is part of the cache format. Equal sizes prefer the baseline.
internal sealed class Image {
    internal readonly int Flash, Ram;
    internal readonly string Digest;

    internal Image(int flash, int ram, string digest) {
        if (flash<=0 || flash>262144 || ram<=0 || ram>8192 || !Regex.IsMatch(digest,@"\A[0-9a-f]{64}\z"))
            throw new FormatException("Invalid firmware measurement");
        Flash=flash; Ram=ram; Digest=digest;
    }
    public override string ToString() {
        return Flash+" "+Ram+" "+Digest;
    }
    internal static Image Parse(string value) {
        string[] fields=value.Split(' ');
        if (fields.Length!=3) throw new FormatException();
        return new Image(int.Parse(fields[0]),int.Parse(fields[1]),fields[2]);
    }
    internal bool Fits(int limit) {
        return ((Flash+255)&~255)<=limit;
    }
    internal static int Select(Image[] trials, int limit) {
        if (trials.Length!=3) throw new ArgumentException();
        int best=0;
        for (int i=1; i<trials.Length; i++) {
            if (trials[i].Fits(limit) && trials[i].Ram<=trials[0].Ram &&
                trials[i].Flash<trials[best].Flash) best=i;
        }
        return trials[best].Fits(limit) ? best : -1;
    }
}

internal static class Results {
    internal static string Encode(string key, Image[] trials) {
        string body=key+"\n"+String.Join("\n",Array.ConvertAll(trials,x=>x.ToString()));
        return body+"\n"+Identity.Hash(body);
    }
    internal static Image[] Decode(string key, string text) {
        string[] lines=text.Split('\n');
        if (lines.Length!=5 || lines[0]!=key) throw new FormatException();
        Image[] images = {Image.Parse(lines[1]),Image.Parse(lines[2]),Image.Parse(lines[3])};
        if (Encode(key,images)!=text) throw new FormatException();
        return images;
    }
}
