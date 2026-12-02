using Microsoft.EntityFrameworkCore.Migrations;

#nullable disable

namespace RfidAccess.Server.Data.Migrations
{
    /// <inheritdoc />
    public partial class PendingOpenCommandIndex : Migration
    {
        /// <inheritdoc />
        protected override void Up(MigrationBuilder migrationBuilder)
        {
            migrationBuilder.CreateIndex(
                name: "IX_Commands_DeviceId_Type",
                table: "Commands",
                columns: new[] { "DeviceId", "Type" },
                unique: true,
                filter: "\"IssuedAtUtc\" IS NULL AND \"Type\" = 'open'");
        }

        /// <inheritdoc />
        protected override void Down(MigrationBuilder migrationBuilder)
        {
            migrationBuilder.DropIndex(
                name: "IX_Commands_DeviceId_Type",
                table: "Commands");
        }
    }
}