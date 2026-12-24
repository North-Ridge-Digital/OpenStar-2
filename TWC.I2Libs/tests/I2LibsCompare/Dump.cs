// Dump: deterministic text form of whatever a TWC.I2Libs call returns, so that the original
// and the rebuilt assembly can be compared without knowing every type by hand.
//   * primitives, strings, enums, DateTime/TimeSpan: invariant text (doubles round-trip "R");
//   * XmlNode: OuterXml; XDocument/XElement: ToString(SaveOptions.DisableFormatting);
//   * dictionaries and sequences: their entries in enumeration order;
//   * other objects: every instance field (public and private, base classes first, by name),
//     to a fixed depth, with a reference guard;
//   * objects of the F# rule engine (TWC.I2FSharpBaseLib, FSharp.Core), delegates, reflection
//     and IO objects: the type name only (their internals are compiler residue that differs
//     by design between the two builds; their behaviour is visible through the results).
using System;
using System.Collections;
using System.Collections.Generic;
using System.Globalization;
using System.Linq;
using System.Reflection;
using System.Text;
using System.Xml;
using System.Xml.Linq;

static class Dump
{
    public static string Of(object o, int maxDepth = 8)
    {
        var sb = new StringBuilder();
        Write(sb, o, 0, maxDepth, new HashSet<object>(RefEq.Instance));
        return sb.ToString();
    }

    sealed class RefEq : IEqualityComparer<object>
    {
        public static readonly RefEq Instance = new RefEq();
        public new bool Equals(object a, object b) => ReferenceEquals(a, b);
        public int GetHashCode(object o) => System.Runtime.CompilerServices.RuntimeHelpers.GetHashCode(o);
    }

    public static string Scalar(object o)
    {
        switch (o)
        {
            case null: return "null";
            case string s: return "\"" + s + "\"";
            case double d: return d.ToString("R", CultureInfo.InvariantCulture);
            case float f: return f.ToString("R", CultureInfo.InvariantCulture);
            case decimal m: return m.ToString(CultureInfo.InvariantCulture);
            case DateTime dt: return dt.ToString("o", CultureInfo.InvariantCulture);
            case TimeSpan ts: return ts.ToString();
            case bool b: return b ? "true" : "false";
            case char c: return "'" + c + "'";
            case Enum e: return e.GetType().Name + "." + e;
            case IFormattable f2 when o.GetType().IsPrimitive: return f2.ToString(null, CultureInfo.InvariantCulture);
        }
        return null;
    }

    static bool Opaque(Type t)
    {
        string asm = t.Assembly.GetName().Name;
        if (asm == "TWC.I2FSharpBaseLib" || asm == "FSharp.Core" || asm == "IronPython" || asm == "IronMath") return true;
        if (typeof(Delegate).IsAssignableFrom(t) || typeof(MemberInfo).IsAssignableFrom(t) || typeof(Assembly).IsAssignableFrom(t)) return true;
        if (typeof(System.IO.Stream).IsAssignableFrom(t) || typeof(System.Text.RegularExpressions.Regex).IsAssignableFrom(t)) return true;
        string ns = t.Namespace ?? "";
        if (ns.StartsWith("System.Threading") || ns.StartsWith("System.Xml.Xsl") || ns.StartsWith("System.Xml.Serialization") || ns.StartsWith("System.Xml.Schema")) return true;
        if (t.FullName == "System.Object") return false;
        return false;
    }

    static void Write(StringBuilder sb, object o, int depth, int maxDepth, HashSet<object> seen)
    {
        string s = Scalar(o);
        if (s != null) { sb.Append(s); return; }
        Type t = o.GetType();
        if (o is XmlNode xn) { sb.Append(xn.OuterXml); return; }
        if (o is XNode xo) { sb.Append(xo is XDocument xd ? xd.ToString(SaveOptions.DisableFormatting) : ((XElement)xo).ToString(SaveOptions.DisableFormatting)); return; }
        if (Opaque(t)) { sb.Append("<" + TypeName(t) + ">"); return; }
        if (depth >= maxDepth) { sb.Append("<" + TypeName(t) + " ...>"); return; }
        if (!t.IsValueType && !seen.Add(o)) { sb.Append("<cycle " + TypeName(t) + ">"); return; }
        try
        {
            if (o is IDictionary dict)
            {
                sb.Append("{");
                bool first = true;
                foreach (DictionaryEntry e in dict)
                {
                    if (!first) sb.Append(", ");
                    first = false;
                    Write(sb, e.Key, depth + 1, maxDepth, seen);
                    sb.Append(": ");
                    Write(sb, e.Value, depth + 1, maxDepth, seen);
                }
                sb.Append("}");
                return;
            }
            if (o is IEnumerable en && !(o is XmlNode))
            {
                sb.Append("[");
                bool first = true;
                foreach (var e in en)
                {
                    if (!first) sb.Append(", ");
                    first = false;
                    Write(sb, e, depth + 1, maxDepth, seen);
                }
                sb.Append("]");
                return;
            }
            if (t.IsGenericType && t.GetGenericTypeDefinition() == typeof(KeyValuePair<,>))
            {
                Write(sb, t.GetProperty("Key").GetValue(o, null), depth + 1, maxDepth, seen);
                sb.Append(": ");
                Write(sb, t.GetProperty("Value").GetValue(o, null), depth + 1, maxDepth, seen);
                return;
            }
            sb.Append(TypeName(t)).Append("{");
            bool f1 = true;
            foreach (var fi in Fields(t))
            {
                if (!f1) sb.Append(", ");
                f1 = false;
                sb.Append(fi.Name).Append("=");
                object v;
                try { v = fi.GetValue(o); } catch (Exception ex) { sb.Append("<" + ex.GetType().Name + ">"); continue; }
                Write(sb, v, depth + 1, maxDepth, seen);
            }
            sb.Append("}");
        }
        finally { if (!t.IsValueType) seen.Remove(o); }
    }

    public static IEnumerable<FieldInfo> Fields(Type t)
    {
        var chain = new List<Type>();
        for (var c = t; c != null && c != typeof(object) && c != typeof(MarshalByRefObject); c = c.BaseType) chain.Insert(0, c);
        foreach (var c in chain)
            foreach (var f in c.GetFields(BindingFlags.Instance | BindingFlags.Public | BindingFlags.NonPublic | BindingFlags.DeclaredOnly).OrderBy(f => f.Name, StringComparer.Ordinal))
                yield return f;
    }

    public static string TypeName(Type t)
    {
        if (!t.IsGenericType) return t.FullName ?? t.Name;
        string n = t.GetGenericTypeDefinition().FullName;
        n = n.Substring(0, n.IndexOf('`'));
        return n + "<" + string.Join(",", t.GetGenericArguments().Select(TypeName).ToArray()) + ">";
    }

    // exception text without stack traces (they carry build-specific method/line information)
    public static string Exc(Exception ex)
    {
        var sb = new StringBuilder();
        for (var e = ex; e != null; e = e.InnerException)
        {
            if (e is TargetInvocationException && e.InnerException != null) continue;
            if (sb.Length > 0) sb.Append(" <- ");
            sb.Append(e.GetType().FullName).Append(": ").Append(e.Message);
        }
        return sb.ToString();
    }
}
