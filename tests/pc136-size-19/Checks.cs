using System;
using System.IO;

internal static class Checks {
    static void Require(bool ok) {
        if (!ok) throw new Exception("R19 check failed");
    }
    static void Reject(string key, string text) {
        try { Results.Decode(key,text); } catch (FormatException) { return; }
        throw new Exception("Accepted corrupt/stale measurement");
    }
    static Image Mock(int flash,int ram) {
        return new Image(flash,ram,new string('a',64));
    }
    public static void Main(string[] args) {
        Image a=Mock(210000,4900), b=Mock(209900,4900), c=Mock(209800,4901);
        Require(Image.Select(new[]{a,b,c},245760)==1);
        Require(Image.Select(new[]{a,a,a},245760)==0);
        Require(Image.Select(new[]{a,c,b},245760)==2);
        Require(Image.Select(new[]{a,c,Mock(211000,4800)},245760)==0);
        Image big=Mock(245761,4910);
        Require(Image.Select(new[]{big,big,big},245760)==-1);
        Require(Image.Select(new[]{big,big,big},253952)==0);
        Require(Image.Select(new[]{big,Mock(245760,4900),big},245760)==1);
        string key=Identity.Hash("profile A"), other=Identity.Hash("profile B");
        string encoded=Results.Encode(key,new[]{a,b,c});
        Require(Image.Select(Results.Decode(key,encoded),245760)==1);
        Reject(other,encoded);
        Reject(key,encoded.Substring(0,encoded.Length-1));
        Reject(key,encoded.Replace("209800","100000"));
        Require(!Program.IsBoard("/*\n#define HW5\n*/\n//#define HW5\n#define HW3","HW5"));
        Require(Program.IsBoard("#define HW3\r\n","HW3"));
        Require(Known.Profiles.Count==101);
        Require(Identity.Firmware(args[0])==Known.Firmware);
        foreach(string profile in Known.Profiles.Values) {
            var fields=profile.Split(' ');
            var image=Image.Parse(String.Join(" ",fields,2,3));
            Require(image.Fits(fields[0].Contains("HW5")?253952:245760));
        }
        Console.WriteLine("R19 PASS selection, limits, RAM, cache validation, firmware and 101 known profiles");
    }
}
