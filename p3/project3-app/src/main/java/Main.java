import connection.DBConnect;
import java.sql.*;

public class Main {
    public static void main(String[] args) {
        Connection con = null;

        try {
            con = DBConnect.getConnection();

            Statement stmt = con.createStatement();

            // DB2 syntax for limiting rows
            String query = "SELECT * FROM Users FETCH FIRST 1 ROWS ONLY";

            ResultSet rs = stmt.executeQuery(query);

            // Print result
            ResultSetMetaData meta = rs.getMetaData();
            int columnCount = meta.getColumnCount();

            while (rs.next()) {
                for (int i = 1; i <= columnCount; i++) {
                    System.out.print(rs.getString(i) + " ");
                }
                System.out.println();
            }

        } catch (SQLException e) {
            e.printStackTrace();
        } finally {
            DBConnect.closeConnection(con);
        }
    }
}