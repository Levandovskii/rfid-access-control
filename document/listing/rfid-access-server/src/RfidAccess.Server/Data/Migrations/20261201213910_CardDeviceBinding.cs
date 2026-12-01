using Microsoft.EntityFrameworkCore.Migrations;

#nullable disable

namespace RfidAccess.Server.Data.Migrations
{
    /// <inheritdoc />
    public partial class CardDeviceBinding : Migration
    {
        /// <inheritdoc />
        protected override void Up(MigrationBuilder migrationBuilder)
        {
            migrationBuilder.AddColumn<int>(
                name: "DeviceId",
                table: "Cards",
                type: "integer",
                nullable: false,
                defaultValue: 0);

            migrationBuilder.UpdateData(
                table: "Cards",
                keyColumn: "Id",
                keyValue: 1,
                columns: new[] { "DeviceId", "Uid" },
                values: new object[] { 1, "1467808E" });

            migrationBuilder.UpdateData(
                table: "Cards",
                keyColumn: "Id",
                keyValue: 2,
                columns: new[] { "DeviceId", "IsActive", "Uid", "UserId" },
                values: new object[] { 1, true, "AB672D54", 1 });

            migrationBuilder.InsertData(
                table: "Cards",
                columns: new[] { "Id", "DeviceId", "IsActive", "Uid", "UserId" },
                values: new object[] { 3, 1, false, "04DEADBE", 2 });

            migrationBuilder.CreateIndex(
                name: "IX_Cards_DeviceId",
                table: "Cards",
                column: "DeviceId");

            migrationBuilder.AddForeignKey(
                name: "FK_Cards_Devices_DeviceId",
                table: "Cards",
                column: "DeviceId",
                principalTable: "Devices",
                principalColumn: "Id",
                onDelete: ReferentialAction.Restrict);
        }

        /// <inheritdoc />
        protected override void Down(MigrationBuilder migrationBuilder)
        {
            migrationBuilder.DropForeignKey(
                name: "FK_Cards_Devices_DeviceId",
                table: "Cards");

            migrationBuilder.DropIndex(
                name: "IX_Cards_DeviceId",
                table: "Cards");

            migrationBuilder.DeleteData(
                table: "Cards",
                keyColumn: "Id",
                keyValue: 3);

            migrationBuilder.DropColumn(
                name: "DeviceId",
                table: "Cards");

            migrationBuilder.UpdateData(
                table: "Cards",
                keyColumn: "Id",
                keyValue: 1,
                column: "Uid",
                value: "04A1B2C3");

            migrationBuilder.UpdateData(
                table: "Cards",
                keyColumn: "Id",
                keyValue: 2,
                columns: new[] { "IsActive", "Uid", "UserId" },
                values: new object[] { false, "04DEADBE", 2 });
        }
    }
}