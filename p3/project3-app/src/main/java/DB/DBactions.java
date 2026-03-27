package DB;

import java.sql.*;
import java.io.*;
import java.nio.charset.StandardCharsets;

public class DBactions {
	Connection con;

	public DBactions(Connection con) {
		this.con = con;
	}

	public void initializeDB() {
		dropTables();
		createTables();
		loadData();
	}

	public void resetDB() {
		dropTables();
		createTables();
		loadData();
	}

	public void createTables() {
		runSqlStatements("createtbl.sql");
	}

	public void dropTables() {
		runSqlStatements("droptbl.sql");
	}

	public void loadData() {
		runSqlStatements("loaddata.sql");
	}

	public void createView() {
		runSqlStatements("Views2.sql");
	}

	private void runSqlStatements(String resourceName) {
		try (
				InputStream is = getClass().getClassLoader().getResourceAsStream(resourceName);
				BufferedReader reader = new BufferedReader(new InputStreamReader(is, StandardCharsets.UTF_8));
				Statement stmt = con.createStatement()) {
			if (is == null) {
				System.err.println("File not found: " + resourceName);
			}

			StringBuilder current = new StringBuilder();
			String line;

			while ((line = reader.readLine()) != null) {
				line = line.trim();

				// skip empty lines and simple SQL comments
				if (line.isEmpty() || line.startsWith("--")) {
					continue;
				}

				current.append(line).append(' ');

				if (line.endsWith(";")) {
					String sql = current.toString().trim();
					sql = sql.substring(0, sql.length() - 1).trim(); // remove trailing ;

					if (!sql.isEmpty()) {
						stmt.execute(sql);
					}

					current.setLength(0);
				}
			}

		} catch (Exception e) {
			System.err.println("Failed to execute SQL statements from " + resourceName + ": " + e.getMessage());
		}
	}

}
