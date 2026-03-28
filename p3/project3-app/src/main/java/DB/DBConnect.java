package DB;

import java.sql.*;

public class DBConnect {

	private static final String url = "jdbc:db2://winter2026-comp421.cs.mcgill.ca:50000/comp421";

	public static Connection getConnection() throws SQLException {
		String GROUPID = "cs421g46";
		String PASSWORD = "group46project";
		return DriverManager.getConnection(url, GROUPID, PASSWORD);
	}

	public static void closeConnection(Connection conn) {
		if (conn != null) {
			try {
				conn.close();
				System.out.println("Connection closed successfully.");
			} catch (SQLException e) {
				System.err.println("Error closing connection: " + e.getMessage());
			}
		}
	}

}
