using RfidAccess.Server.Services;

namespace RfidAccess.Server.Tests;

public class UidNormalizerTests
{
    [Theory]
    [InlineData("04A1B2C3", "04A1B2C3")]
    [InlineData("04:a1 b2-c3", "04A1B2C3")]
    [InlineData("a9 bd c1 b9", "A9BDC1B9")]
    [InlineData("1467808E", "1467808E")]
    public void NormalizeReturnsCanonicalUid(string input, string expected)
    {
        Assert.Equal(expected, UidNormalizer.Normalize(input));
    }

    [Theory]
    [InlineData(null)]
    [InlineData("")]
    [InlineData("1234")]
    [InlineData("04A1B2C3D4")]
    [InlineData("ZZZZZZZZ")]
    public void NormalizeRejectsInvalidUid(string? input)
    {
        Assert.Null(UidNormalizer.Normalize(input));
    }
}

public class AccessListHasherTests
{
    [Fact]
    public void HashUidMatchesFirmwareVector()
    {
        var hash = AccessListHasher.HashUid("door-1", "1467808E");

        Assert.Equal(
            "d5bfc5298ff9cfc84dadfc3816d632a8ac7d1ccb5effd77a6ef5706b88694646",
            hash);
    }

    [Fact]
    public void ComputeVersionMatchesSortedUidVector()
    {
        var version = AccessListHasher.ComputeVersion(["1467808E", "AB672D54"]);

        Assert.Equal(
            "274d7c289b38e1d9dcf371448acb0d08d5935546b98cc0068d739a45ce17264d",
            version);
    }
}