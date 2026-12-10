using Microsoft.EntityFrameworkCore.Migrations;

#nullable disable

namespace RfidAccess.Server.Data.Migrations
{
    /// <inheritdoc />
    public partial class RotateDeviceKey : Migration
    {
        /// <inheritdoc />
        protected override void Up(MigrationBuilder migrationBuilder)
        {
            migrationBuilder.UpdateData(
                table: "devices",
                keyColumn: "id",
                keyValue: 1,
                column: "api_key_hash",
                value: new byte[] { 128, 233, 204, 153, 80, 38, 45, 55, 24, 232, 159, 69, 116, 242, 242, 168, 116, 45, 234, 42, 249, 126, 55, 30, 97, 69, 185, 232, 95, 144, 178, 216 });
        }

        /// <inheritdoc />
        protected override void Down(MigrationBuilder migrationBuilder)
        {
            migrationBuilder.UpdateData(
                table: "devices",
                keyColumn: "id",
                keyValue: 1,
                column: "api_key_hash",
                value: new byte[] { 126, 159, 143, 209, 17, 128, 43, 229, 108, 55, 157, 89, 120, 66, 226, 155, 44, 235, 211, 95, 242, 19, 61, 67, 26, 73, 250, 85, 106, 24, 112, 78 });
        }
    }
}
