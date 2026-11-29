package pojo;

import lombok.AllArgsConstructor;
import lombok.Data;
import lombok.NoArgsConstructor;
import org.springframework.data.annotation.Id;

import java.util.List;

/**
 * DataStructure
 * <p>
 *
 * @author LRR
 * @since 2025/4/15
 */
@Data
@NoArgsConstructor
@AllArgsConstructor
public class DataStructure {
    @Id
    private String id;
    private String name;
    private List<FieldStructure> fieldStructures;
}
