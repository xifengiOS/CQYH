using LanzouDownloader.Services;
using LanzouDownloader.Services.Resolvers;
using LanzouDownloader.Options;
using LanzouDownloader.Models;
using LanzouDownloader.Security;
using Microsoft.Extensions.Logging.Abstractions;
using Microsoft.Extensions.Options;
using System.Net.Http.Headers;
namespace Wushuang.Launcher;

internal sealed class Share : IHttpClientFactory,IOptionsMonitor<DownloaderOptions>,IDisposable
{
    // Schema 1 uses this original value as the signed release-channel identity.
    internal const string Channel=CompileTimeConfig.DefaultShareUrl;
    private CloudAddress address;
    internal void Switch(CloudAddress next)=>address=next;
    public DownloaderOptions CurrentValue {get;}=CompileTimeConfig.CreateOptions();
    public DownloaderOptions Get(string? name)=>CurrentValue;
    public IDisposable? OnChange(Action<DownloaderOptions,string?> listener)=>null;
    private readonly IlanzouNativeResolver native;
    private readonly LanzouLinkResolver resolver;
    private readonly HttpClient http=new(new HttpClientHandler{AllowAutoRedirect=false,UseCookies=false}){Timeout=TimeSpan.FromSeconds(35)};
    private readonly HttpClient api=Client(true),probe=Client(false);
    public HttpClient CreateClient(string name)=>name=="Api"?api:probe;
    static HttpClient Client(bool auto)=>new(new HttpClientHandler{
        AllowAutoRedirect=auto,UseCookies=false,AutomaticDecompression=DecompressionMethods.GZip|DecompressionMethods.Deflate
    }){Timeout=TimeSpan.FromSeconds(30)};
    public Share(CloudAddress site)
    {
        address=site;
        CurrentValue.Parser.MaxShareItems=150000;
        CurrentValue.Parser.MaxFolderDepth=40;
        var probe=new HttpProbeHelper(this,this,NullLogger<HttpProbeHelper>.Instance);
        native=new(this,probe,new HostRateLimiter(),new NoOpBrowserAssistResolver(),this,NullLogger<IlanzouNativeResolver>.Instance);
        resolver=new(new[]{native},this);
    }
    public void Dispose(){api.Dispose();probe.Dispose();http.Dispose();}
    internal async Task<List<ShareFileItem>> ListAsync(HashSet<string>? folders,CancellationToken ct)
    {
        var prefix=address.Prefix;
        native.IncludeDirectory=dir=>prefix.StartsWith(dir+"/",StringComparison.OrdinalIgnoreCase) ||
            (dir.StartsWith(prefix,StringComparison.OrdinalIgnoreCase) && (folders==null||folders.Contains(dir[prefix.Length..])));
        var result=await UpdateSourceException.Run(folders?.Count>0?"U15":"U14",()=>resolver.ResolveShareAsync(address.Url,address.Code,false,ct),ct);
        if(result.RequiresPasscode)throw new ShareCodeException();
        if(prefix.Length==0)return result.Files;
        var rows=result.Files.Where(f=>f.RelativePath.StartsWith(prefix,StringComparison.OrdinalIgnoreCase)).ToList();
        foreach(var f in rows)f.RelativePath=f.RelativePath[prefix.Length..];
        return rows;
    }
    internal async Task<HttpResponseMessage> OpenAsync(ShareFileItem item,long offset,CancellationToken ct)
    {
        var link=await UpdateSourceException.Run("U16",()=>resolver.ResolveDirectDownloadAsync(item,address.Code,ct),ct,item.RelativePath==CloudPlan.Index?3:1);
        var uri=await UrlSecurityValidator.ValidateExternalHttpUrlAsync(link.DirectUrl,false,ct);
        for(int i=0;i<9;i++)
        {
            using var req=new HttpRequestMessage(HttpMethod.Get,uri);
            foreach(var h in link.RequiredHeaders)req.Headers.TryAddWithoutValidation(h.Key,h.Value);
            req.Headers.TryAddWithoutValidation("User-Agent",CurrentValue.Parser.UserAgent);
            req.Headers.Range=new RangeHeaderValue(offset,null);
            var resp=await http.SendAsync(req,HttpCompletionOption.ResponseHeadersRead,ct);
            if(!HttpProbeHelper.IsRedirect(resp.StatusCode))return resp;
            using(resp)uri=await HttpProbeHelper.ResolveAndValidateRedirectAsync(uri,resp.Headers.Location??throw new InvalidDataException(),false,ct);
        }
        throw new HttpRequestException("重定向过多");
    }
}


internal sealed class UpdateSourceException(string code, Exception cause)
    : IOException(code, cause)
{
    internal string Code { get; } = code;

    internal static async Task<T> Run<T>(string stage, Func<Task<T>> fetch, CancellationToken ct, int attempts=3)
    {
        for(int n=1;;n++)
        {
            ct.ThrowIfCancellationRequested();
            try { return await fetch(); }
            catch(Exception ex) when(!ct.IsCancellationRequested &&
                ex is InvalidOperationException or HttpRequestException or TaskCanceledException)
            {
                var status=(ex as HttpRequestException)?.StatusCode;
                if((int?)status==429) throw new UpdateSourceException("U18",ex);
                if(n>=attempts || (int?)status is >=400 and <500 && (int?)status!=408)
                    throw new UpdateSourceException(stage,ex);
                await Task.Delay(n*900+Random.Shared.Next(250),ct);
            }
        }
    }
}
