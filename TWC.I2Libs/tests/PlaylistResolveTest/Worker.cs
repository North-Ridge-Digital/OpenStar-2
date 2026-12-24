// Worker: runs inside one side's AppDomain (ApplicationBase = that side's bin directory, so TWC.I2Libs
// is either the unit's original or the rebuilt assembly). It stores the synthetic fixture through
// TWC.I2Libs' DataAccessLayer into the side's scratch root and builds flavor domestic/ldlE with
// PlaylistBuilder, returning the LoadPlaylist document XML (or "null" / "EXC ...").
using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Text;
using System.Threading;
using System.Xml;
using TWC.I2.PlaylistManagement;
using TWC.I2.Util.DataAccess;
using TWC.SE.Util.BackChannelEvents;
using TWC.Util.Logging;
using IConfig = TWC.I2.Util.Config;

public sealed class Worker : MarshalByRefObject, IWorker
{
    public override object InitializeLifetimeService() => null;

    string side, root, viz;

    public string Init(string side, string root, string viz)
    {
        this.side = side;
        this.root = root;
        this.viz = viz;
        var en = CultureInfo.GetCultureInfo("en-US");
        Thread.CurrentThread.CurrentCulture = en;
        Thread.CurrentThread.CurrentUICulture = en;
        Log.ClearHandlers();
        Log.SetLogLevel(Log.EntryType.Info);
        Log.SetErrorProcessingMode(Log.ErrorProcessingMode.Continue);
        IConfig.RootPath = root;
        IConfig.VizRoot = viz;
        IConfig.MapsRoot = Path.Combine(root, "Maps");
        IConfig.AltVolatileRoot = Path.Combine(root, "AltVolatile");
        IConfig.Platform = IConfig.HeadendProvisionEnum.I2XD;
        IConfig.HeadendProvisionType = IConfig.HeadendProvisionEnum.I2XD;
        IConfig.MaxImageCuts = 1;
        EventLogger.LogDir = Path.Combine(root, "Events");
        return typeof(PlaylistBuilder).Assembly.Location;
    }

    public string Run(bool withData)
    {
        try
        {
            Directory.CreateDirectory(Path.Combine(root, @"Data\DAL"));
            using (var dal = new DataAccessLayer())
            {
                Store(dal, LfRecord());
                Store(dal, Mapping("ObsIconMapping"));
                Store(dal, Mapping("FcstIconMapping"));
                Store(dal, Mapping("WxManMapping"));
                if (withData)
                {
                    Store(dal, CurrentObservations());
                    Store(dal, DailyForecast());
                    Store(dal, HourlyForecast());
                    Store(dal, ClimatologyRecord());
                    Store(dal, DerivedAlmanacRecord());
                }
            }
            ProductConfig.ResetMachineConfig();
            using (var dal = new DataAccessLayer())
            {
                var pp = new PlaylistParameters("ldl_resolve_test", "domestic/ldlE", 72000, 1, "");
                var b = new PlaylistBuilder(dal, pp);
                XmlDocument doc = b.GeneratePlaylist();
                return doc == null ? "null" : doc.OuterXml;
            }
        }
        catch (Exception e)
        {
            return "EXC " + e.GetType().FullName + ": " + e.Message + "\n" + e.StackTrace;
        }
    }

    static void Store(DataAccessLayer dal, XmlDocument doc)
    {
        var copy = new XmlDocument();
        copy.LoadXml(doc.OuterXml);
        dal.Store(copy);
    }

    static XmlDocument Parse(string xml)
    {
        var d = new XmlDocument();
        d.LoadXml(xml);
        return d;
    }

    static long Epoch(DateTime utc)
    {
        return (long)(utc - new DateTime(1970, 1, 1, 0, 0, 0, DateTimeKind.Utc)).TotalSeconds;
    }

    // ---- fixture: the unit's primary location USOR0175 (Jefferson, OR) ------------------------
    // Key parts the views use for this location (I2Content Managed\DataViewDescriptors\LocalObs.xml):
    //   LFRecord 1_US_USOR0175: coopId 72694013, primTecci T72694013 (CurrentObservations key),
    //   obsStn KSLE, cliStn 358095 (ClimatologyRecord key); DailyForecast/HourlyForecast key is coopId.
    const string LocKey = "1_US_USOR0175";
    const string CoopId = "72694013";
    const string Tecci = "T72694013";
    const string CliStn = "358095";
    const string Off = "-0800";

    static XmlDocument LfRecord()
    {
        string d = DateTime.Now.ToString("yyyyMMddHHmmss");
        return Parse("<LFRecord><action>1</action><LFHdr><locType>1</locType><locId>USOR0175</locId><procTm>" + d + "</procTm></LFHdr>" +
            "<LFData><cityNm>JEFFERSON</cityNm><stCd>OR</stCd><prsntNm>Jefferson</prsntNm><cntryCd>US</cntryCd><coopId>" + CoopId + "</coopId>" +
            "<lat>44.72</lat><long>-123.01</long><obsStn>KSLE</obsStn><cliStn>" + CliStn + "</cliStn><primTecci>" + Tecci + "</primTecci>" +
            "<tmZnNm>Pacific Standard Time</tmZnNm><tmZnAbbr>PST</tmZnAbbr><dmaCd>820</dmaCd><zip2locId>97352</zip2locId>" +
            "<tPrsntNm>Jefferson</tPrsntNm><wrlsPrsntNm>Jefferson</wrlsPrsntNm></LFData></LFRecord>");
    }

    static XmlDocument Mapping(string name)
    {
        if (name == "WxManMapping")
            return Parse("<Mapping id=\"test\" name=\"WxManMapping\"><Entry key=\"wx1050\"><DayIcon>SunnyCool</DayIcon><NightIcon /></Entry></Mapping>");
        return Parse("<Mapping id=\"test\" name=\"" + name + "\"><Entry key=\"3200\"><DayIcon>Sun</DayIcon><NightIcon>Moon</NightIcon>" +
            "<DayIconFile>sunnyday</DayIconFile><NightIconFile>clearnight</NightIconFile><OneLineWxPhrase>Sunny</OneLineWxPhrase>" +
            "<TwoLineWxPhrase1>Sunny</TwoLineWxPhrase1><TwoLineWxPhrase2></TwoLineWxPhrase2>" +
            "<ThreeLineWxPhrase1>Sunny</ThreeLineWxPhrase1><ThreeLineWxPhrase2></ThreeLineWxPhrase2><ThreeLineWxPhrase3></ThreeLineWxPhrase3></Entry></Mapping>");
    }

    static XmlDocument CurrentObservations()
    {
        DateTime now = DateTime.Now;
        long obsEpoch = Epoch(DateTime.UtcNow);
        long expEpoch = obsEpoch + 3600;
        string obsLocal = now.ToString("yyyy-MM-dd'T'HH:mm:ss") + Off;
        string sunrise = now.ToString("yyyy-MM-dd") + "T07:46:25" + Off;
        string sunset = now.ToString("yyyy-MM-dd") + "T17:18:13" + Off;
        return Parse("<CurrentObservations><metadata><language>en-US</language><version>1</version><latitude>44.72</latitude><longitude>-123.01</longitude>" +
            "<units>e</units><expire_time_gmt>" + expEpoch + "</expire_time_gmt><status_code>200</status_code></metadata>" +
            "<observation><class>observation</class><expire_time_gmt>" + expEpoch + "</expire_time_gmt><obs_time>" + obsEpoch + "</obs_time>" +
            "<obs_time_local>" + obsLocal + "</obs_time_local><wdir>260</wdir><icon_code>32</icon_code><icon_extd>3200</icon_extd>" +
            "<sunrise>" + sunrise + "</sunrise><sunset>" + sunset + "</sunset><day_ind>D</day_ind><uv_index>2</uv_index><uv_warning>0</uv_warning>" +
            "<wxman>wx1050</wxman><obs_qualifier_code /><ptend_code>1</ptend_code><dow>" + now.DayOfWeek + "</dow><wdir_cardinal>W</wdir_cardinal>" +
            "<uv_desc>Low</uv_desc><phrase_12char>Sunny</phrase_12char><phrase_22char>Sunny</phrase_22char><phrase_32char>Sunny</phrase_32char>" +
            "<ptend_desc>Rising</ptend_desc><sky_cover>Clear</sky_cover><clds>CLR</clds><obs_qualifier_severity />" +
            "<imperial><wspd>4</wspd><gust /><vis>10.000</vis><mslp>1012.6</mslp><altimeter>29.90</altimeter><temp>53</temp><dewpt>34</dewpt><rh>47</rh>" +
            "<wc>53</wc><hi>53</hi><temp_max_24hour>60</temp_max_24hour><temp_min_24hour>32</temp_min_24hour><pchange>0.01</pchange>" +
            "<feels_like>53</feels_like><snow_1hour>0.0</snow_1hour><snow_6hour>0.0</snow_6hour><snow_24hour>0.0</snow_24hour><snow_mtd>0.0</snow_mtd>" +
            "<snow_season>0.0</snow_season><snow_ytd>0.0</snow_ytd><ceiling /><precip_1hour>0.00</precip_1hour><precip_6hour>0.00</precip_6hour>" +
            "<precip_24hour>0.00</precip_24hour><precip_mtd>0.00</precip_mtd><precip_ytd>0.00</precip_ytd>" +
            "<obs_qualifier_100char /><obs_qualifier_50char /><obs_qualifier_32char /></imperial></observation>" +
            "<clientKey>" + Tecci + "</clientKey></CurrentObservations>");
    }

    static string DayPart(string tag, string validLocal, string dayInd, string temp, string phrase)
    {
        string p1 = phrase.Split(' ')[0];
        return "<" + tag + "><fcst_valid_local>" + validLocal + "</fcst_valid_local><day_ind>" + dayInd + "</day_ind><temp>" + temp + "</temp>" +
            "<hi>" + temp + "</hi><wc>" + temp + "</wc><pop>0</pop><icon_extd>3200</icon_extd><icon_code>32</icon_code><wxman>wx1050</wxman>" +
            "<phrase_12char>" + phrase + "</phrase_12char><phrase_22char>" + phrase + "</phrase_22char><phrase_32char>" + phrase + "</phrase_32char>" +
            "<subphrase_pt1>" + p1 + "</subphrase_pt1><subphrase_pt2 /><subphrase_pt3 /><precip_type /><rh>45</rh><wspd>5</wspd><wdir>260</wdir>" +
            "<wdir_cardinal>W</wdir_cardinal><clds>CLR</clds><shortcast>" + phrase + "</shortcast><narrative>" + phrase + "</narrative>" +
            "<qpf>0.0</qpf><snow_qpf>0.0</snow_qpf><snow_code /><uv_index_raw>2</uv_index_raw><uv_index>2</uv_index><uv_warning>0</uv_warning>" +
            "<uv_desc>Low</uv_desc><golf_index>5</golf_index><golf_category>Good</golf_category></" + tag + ">";
    }

    static XmlDocument DailyForecast()
    {
        DateTime now = DateTime.Now;
        long expEpoch = Epoch(DateTime.UtcNow) + 7200;
        var sb = new StringBuilder();
        sb.Append("<DailyForecast id=\"0\" locationKey=\"" + CoopId + "\" isWxScan=\"0\"><metadata><language>en-US</language><version>1</version><expire_time_gmt>").Append(expEpoch).Append("</expire_time_gmt></metadata><forecasts>");
        for (int off = -1; off <= 5; off++)
        {
            DateTime d = now.Date.AddDays(off);
            string date = d.ToString("yyyy-MM-dd");
            string dow = d.DayOfWeek.ToString();
            string dayLocal = date + "T07:00:00" + Off;
            string nightLocal = date + "T19:00:00" + Off;
            sb.Append("<forecast><class>fod_long_range_daily</class><expire_time_gmt>").Append(expEpoch).Append("</expire_time_gmt>")
              .Append("<fcst_valid_local>").Append(dayLocal).Append("</fcst_valid_local><num>").Append(off + 2).Append("</num>")
              .Append("<max_temp>66</max_temp><min_temp>38</min_temp><dow>").Append(dow).Append("</dow>")
              .Append("<sunrise>").Append(date).Append("T07:46:25").Append(Off).Append("</sunrise>")
              .Append("<sunset>").Append(date).Append("T17:18:13").Append(Off).Append("</sunset>")
              .Append("<moonrise>").Append(date).Append("T14:07:39").Append(Off).Append("</moonrise>")
              .Append("<moonset>").Append(date).Append("T03:54:32").Append(Off).Append("</moonset>")
              .Append("<qualifier_code /><qualifier />")
              .Append(DayPart("day", dayLocal, "D", "66", "Sunny"))
              .Append(DayPart("night", nightLocal, "N", "38", "Clear"))
              .Append("</forecast>");
        }
        sb.Append("</forecasts><clientKey>").Append(CoopId).Append("</clientKey></DailyForecast>");
        return Parse(sb.ToString());
    }

    static XmlDocument HourlyForecast()
    {
        DateTime now = DateTime.Now;
        long expEpoch = Epoch(DateTime.UtcNow) + 7200;
        DateTime baseHour = new DateTime(now.Year, now.Month, now.Day, now.Hour, 0, 0);
        var sb = new StringBuilder();
        sb.Append("<HourlyForecast id=\"0\" locationKey=\"" + CoopId + "\" isWxScan=\"0\"><metadata><language>en-US</language><version>1</version><expire_time_gmt>").Append(expEpoch).Append("</expire_time_gmt></metadata><forecasts>");
        for (int h = -2; h <= 48; h++)
        {
            DateTime t = baseHour.AddHours(h);
            string local = t.ToString("yyyy-MM-dd'T'HH:mm:ss") + Off;
            string dayInd = (t.Hour >= 7 && t.Hour < 20) ? "D" : "N";
            sb.Append("<forecast><class>fod_short_range_hourly</class><expire_time_gmt>").Append(expEpoch).Append("</expire_time_gmt>")
              .Append("<fcst_valid_local>").Append(local).Append("</fcst_valid_local><num>").Append(h + 3).Append("</num>")
              .Append("<day_ind>").Append(dayInd).Append("</day_ind><temp>50</temp><dewpt>34</dewpt><hi>50</hi><wc>50</wc><feels_like>50</feels_like>")
              .Append("<icon_extd>3200</icon_extd><wxman>wx1050</wxman><icon_code>32</icon_code><dow>").Append(t.DayOfWeek).Append("</dow>")
              .Append("<phrase_12char>Sunny</phrase_12char><phrase_22char>Sunny</phrase_22char><phrase_32char>Sunny</phrase_32char>")
              .Append("<subphrase_pt1>Sunny</subphrase_pt1><subphrase_pt2 /><subphrase_pt3 /><pop>0</pop><precip_type /><qpf>0.0</qpf><snow_qpf>0.0</snow_qpf>")
              .Append("<rh>45</rh><wspd>5</wspd><wdir>260</wdir><wdir_cardinal>W</wdir_cardinal><gust /><clds>CLR</clds><vis>10.0</vis><mslp>1012.0</mslp>")
              .Append("<uv_index_raw>2</uv_index_raw><uv_index>2</uv_index><uv_warning>0</uv_warning><uv_desc>Low</uv_desc><golf_index>5</golf_index><golf_category>Good</golf_category><severity>1</severity></forecast>");
        }
        sb.Append("</forecasts><clientKey>").Append(CoopId).Append("</clientKey></HourlyForecast>");
        return Parse(sb.ToString());
    }

    static XmlDocument ClimatologyRecord()
    {
        DateTime now = DateTime.Now;
        var sb = new StringBuilder();
        sb.Append("<ClimatologyRecord><Key>").Append(CliStn).Append("</Key>");
        for (int off = -2; off <= 5; off++)
        {
            DateTime d = now.Date.AddDays(off);
            sb.Append("<ClimoRec loc=\"").Append(CliStn).Append("\" year=\"").Append(d.Year).Append("\" month=\"").Append(d.ToString("MM"))
              .Append("\" day=\"").Append(d.ToString("dd")).Append("\" avgHigh=\"62\" avgLow=\"36\" recHigh=\"77\" recLow=\"18\" recHighYear=\"2009\" recLowYear=\"1959\" />");
        }
        sb.Append("</ClimatologyRecord>");
        return Parse(sb.ToString());
    }

    static XmlDocument DerivedAlmanacRecord()
    {
        DateTime now = DateTime.Now;
        string today = now.ToString("yyyyMMdd");
        string procTm = DateTime.UtcNow.AddHours(12).ToString("yyyyMMddHHmmss");
        var sb = new StringBuilder();
        sb.Append("<DerivedAlmanacRecord><DFHdr><coopId>").Append(CoopId).Append("</coopId><procTm>").Append(procTm).Append("</procTm><key>").Append(CoopId).Append("</key></DFHdr>")
          .Append("<AlmanacData locValDay=\"").Append(today).Append("\" date=\"").Append(today).Append("\" sunrise=\"07:46:25 AM\" sunset=\"05:18:13 PM\" moonrise=\"02:07:39 PM\" moonset=\"03:54:32 AM\"><MoonPhases>");
        for (int i = 0; i < 5; i++)
            sb.Append("<MoonPhase><date>").Append(today).Append("</date><icon>FULL</icon><phase>FULL MOON</phase></MoonPhase>");
        sb.Append("</MoonPhases></AlmanacData></DerivedAlmanacRecord>");
        return Parse(sb.ToString());
    }
}
